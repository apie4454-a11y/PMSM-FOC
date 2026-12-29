#include "DAVE.h"
#include "SEGGER_RTT.h"
#include <math.h>

/* ---------------------------------------------------------------------------
 * Stage C-I: open-loop spin, current sensing, encoder angle, id/iq,
 *            closed current loop (FOC), speed estimate, speed loop
 *
 *   ctrl_mode = 0: OPEN LOOP (imposed theta_e, V_amp, f_target), id/iq only
 *                  observed (Stages C-F).
 *   ctrl_mode = 1: CURRENT LOOP: PI on id and iq with the encoder angle,
 *                  references id_ref, iq_ref (Stage G).
 *   ctrl_mode = 2: SPEED LOOP: outer PI sets iq from rpm_ref (Stage I),
 *                  inner current loop as in mode 1 (id_ref still used).
 *   Change ctrl_mode, id_ref, iq_ref live in the Expressions view.
 *
 *   PWM A : PWM_CCU8_0 ch1  -> P0.3   -> shield D6
 *   PWM B : PWM_CCU8_0 ch2  -> P2.11  -> shield D10
 *   PWM C : PWM_CCU8_1 ch1  -> P5.10  -> shield D5
 *   Enable: P1.0 -> shield D8, toggled by BUTTON2 (P15.12)
 *   ia    : shield A0 -> P14.0 (VADC G0 CH0)
 *   ib    : shield A2 -> P14.2 (VADC G0 CH2)
 *   enc   : AS5048A PWM out -> P1.1 (CCU4 capture, CAPTURE_0)
 *           encoder powered from the shield encoder header (VDD = 3.3 V, GND)
 *
 * Timing (set up in DAVE, no manual interrupt code):
 *   CCU80 slice 2 period match (top of the centre-aligned count)
 *     -> SR2 -> VADC G0 scan trigger -> converts Channel_A, Channel_B
 *     -> end of scan -> Current_Sample_ISR (every 50 us)
 *
 * The tuning values are volatile so they can be changed live in the
 * debugger's Expressions view.
 * ------------------------------------------------------------------------- */

#define TWO_PI      6.28318531f
#define TS          50e-6f          /* PWM / ISR period: 20 kHz            */
#define VDC         12.0f           /* DC bus voltage                      */
#define DUTY_MIN    0.05f           /* keep duties away from 0 % and 100 % */
#define DUTY_MAX    0.95f

/* ACS712ELC-05B: 185 mV/A at 5 V supply, output scales with supply.
 * Shield VDD = 3.3 V -> about 185 * 3.3/5 = 122 mV/A (to be verified).
 * ADC: 12 bit, 3.3 V reference -> 4096 counts / 3.3 V.                     */
#define ADC_COUNTS_PER_VOLT  (4096.0f / 3.3f)
#define CAL_SAMPLES          4000U  /* 0.2 s of samples for the zero offset */

/* --- open-loop tuning ---------------------------------------------------- */
volatile float V_amp    = 1.5f;     /* phase voltage amplitude [V]          */
volatile float f_target = 0.0f;    /* electrical frequency target [Hz]     */
volatile float f_ramp   = 2.0f;     /* ramp rate toward f_target [Hz/s]     */

/* --- current sensing ----------------------------------------------------- */
volatile float sens_V_per_A = 0.122f;   /* ACS712 sensitivity at 3.3 V supply */

volatile uint16_t ia_raw = 0U, ib_raw = 0U;       /* ADC counts            */
volatile float    ia_offset = 2048.0f, ib_offset = 2048.0f;  /* zero-current counts */
volatile uint8_t  cal_done = 0U;                   /* 1 after offset calibration */
volatile uint8_t  cal_request = 0U;                /* set by main: recalibrate now */
volatile uint32_t cal_count = 0U;                  /* number of calibrations done */
volatile float    ia = 0.0f, ib = 0.0f, ic = 0.0f; /* phase currents [A]   */

/* peaks over the last second, for checking amplitude without a plot */
volatile float ia_max = 0.0f, ia_min = 0.0f, ib_max = 0.0f, ib_min = 0.0f;
/* RMS over the last second: less sensitive to noise spikes than peaks.
 * For a sine, amplitude = 1.414 * RMS.                                     */
volatile float ia_rms = 0.0f, ib_rms = 0.0f;

/* --- state --------------------------------------------------------------- */
volatile float    f_elec    = 0.0f; /* present electrical frequency [Hz]   */
volatile float    theta_e   = 0.0f; /* imposed electrical angle [rad]      */
volatile uint32_t isr_count = 0U;   /* should rise by 20000 every second   */

/* --- encoder (AS5048A PWM output) ----------------------------------------
 * One PWM frame = 4119 encoder clock periods: 16 fixed high periods, then
 * 0..4095 high periods for the angle, then low for the rest. The frame
 * frequency (~1 kHz) drifts with the chip's oscillator, so the angle is
 * taken from the ratio high/period, never from the high time alone:
 *     counts = (t_high / t_period) * 4119 - 16      (0..4095 = 0..360 deg)
 * ------------------------------------------------------------------------- */
#define POLE_PAIRS      11U
#define ENC_FRAME       4119.0f
#define ENC_HEADER      16.0f

/* Rotor electrical angle from the encoder (measured in Topic 7, standstill):
 *   theta_rot = -(counts * 11 * 2pi/4096) + ENC_OFFSET      (mod 2pi)
 * minus sign: the encoder counts opposite to theta_e.
 * ENC_OFFSET = -67.0 deg: encoder zero vs electrical zero (phase A axis).   */
#define ENC_RAD_PER_COUNT  ((float)POLE_PAIRS * TWO_PI / 4096.0f)
#define ENC_OFFSET         (-67.0f * TWO_PI / 360.0f)

volatile uint32_t enc_period = 0U, enc_high = 0U; /* capture timer ticks   */
volatile int32_t  enc_counts = 0;                 /* 0..4095 mechanical    */
volatile uint32_t enc_mech_ddeg = 0U;             /* mech angle, 0.1 deg   */
volatile uint32_t enc_elec_deg = 0U;              /* raw electrical angle, deg (no offset) */
volatile uint32_t enc_frames = 0U;                /* new encoder frames (~1100 per s) */
volatile float    theta_rot = 0.0f;               /* rotor electrical angle [rad] */
#define ENC_MAX_JUMP    200    /* [counts] max plausible change between frames */
#define ENC_MAX_REJECT  3U     /* accept anyway after this many rejects in a row */
volatile uint32_t enc_rejects = 0U;               /* rejected readings (total) */

/* --- Clarke / Park ------------------------------------------------------- */
volatile float i_alpha = 0.0f, i_beta = 0.0f;     /* stator frame [A]      */
volatile float id = 0.0f, iq = 0.0f;              /* rotor frame [A]       */
volatile float id_avg = 0.0f, iq_avg = 0.0f;      /* 100 ms averages [A]   */
volatile float ia_avg = 0.0f, ib_avg = 0.0f;      /* 100 ms averages [A], for diagnosis */

/* --- current loop (Stage G) ----------------------------------------------
 * PI on id and iq, designed like the Simulink model (Motor_Parameters.m),
 * by pole-zero cancellation:
 *   Kp = L * w_bw   sets the crossover (bandwidth)
 *   Ki = R * w_bw   puts the PI zero (Ki/Kp = R/L) on the motor pole
 * Bandwidth 500 Hz (the model used 2 kHz, but without the real delay):
 *   delay ~1.5 PWM periods = 75 us -> phase margin 90 - 360*f_bw*75us
 *   = 76 deg at 500 Hz (36 deg at 2 kHz), and room if the real L is smaller
 *   than assumed (real crossover = Kp / L_real).
 * Result: Kp = 6.283 V/A, Ki = 8796 V/(A s). Both stay volatile, so they can
 * still be tuned live in the Expressions view.
 * Output limit V_lim [V] on |(vd, vq)|; the bus allows at most 6 V with
 * duty = 0.5 + v/12. V_lim also caps the speed if the motor runs free.     */
#define R_PHASE   2.8f      /* [ohm] per phase (model value; G2 measured 2.94) */
#define L_PHASE   0.002f    /* [H]   assumed, not measured                     */
#define F_BW_I    500.0f    /* [Hz]  current-loop bandwidth                    */

volatile uint8_t ctrl_mode = 0U;          /* 0 = open loop, 1 = current loop */
volatile float   id_ref = 0.0f;           /* [A] */
volatile float   iq_ref = 0.0f;           /* [A] */
volatile float   Kp_i   = L_PHASE * TWO_PI * F_BW_I;   /* = 6.283 V/A     */
volatile float   Ki_i   = R_PHASE * TWO_PI * F_BW_I;   /* = 8796 V/(A s)  */
volatile float   V_lim  = 2.0f;           /* [V], max 6 */
volatile float   I_trip = 1.2f;           /* [A] any phase above this -> driver off */
volatile float   vd = 0.0f, vq = 0.0f;    /* PI outputs [V] */
volatile float   vd_avg = 0.0f, vq_avg = 0.0f;  /* 100 ms averages [V] */
volatile uint8_t drv_on = 0U;             /* 1 = DRV8313 enabled (set by main) */
volatile uint8_t trip = 0U;               /* 1 = overcurrent trip happened */

/* --- speed estimate (Stage H) --------------------------------------------
 * The encoder angle changes only every ~0.9 ms (one PWM frame), in steps,
 * so differentiating it every 50 us would give spikes. Instead:
 *   1. every SPEED_N ISRs (5 ms) take the change in encoder counts,
 *      wrapped to -2048..+2047 (handles the 4095 -> 0 jump),
 *   2. raw speed = change / 5 ms, converted to rpm (1 count per 5 ms
 *      = 60 / (4096 * 0.005) = 2.93 rpm),
 *   3. low-pass filter: speed += SPEED_ALPHA * (raw - speed),
 *      time constant about 5 ms * (1 - a) / a = 20 ms for a = 0.2.
 * Sign: positive in the direction +iq drives and theta_e increases in open
 * loop, i.e. DEcreasing encoder counts (the encoder counts the other way).
 * Wrap limit: 2048 counts per 5 ms = 6000 rpm, far above this motor.      */
#define SPEED_N         100U                          /* 100 ISRs = 5 ms */
#define SPEED_T         ((float)SPEED_N * TS)         /* 0.005 s         */
#define SPEED_ALPHA     0.2f
#define RPM_PER_COUNT   (60.0f / (4096.0f * SPEED_T)) /* 2.93 rpm        */

volatile float speed_rpm_raw = 0.0f;      /* unfiltered, every 5 ms [rpm] */
volatile float speed_rpm     = 0.0f;      /* filtered [rpm] (mechanical)  */
volatile float omega_e       = 0.0f;      /* filtered, electrical [rad/s] */

/* --- speed loop (Stage I) -------------------------------------------------
 * Outer PI: speed error -> iq_ref for the current loop (ctrl_mode = 2).
 * Same design method as the Simulink model and the current loop, now on the
 * mechanical plant  T = J*dw/dt + B*w,  with torque T = Kt * iq:
 *   Kp_w = J * w_bw / Kt     sets the crossover (bandwidth)
 *   Ki_w = B * w_bw / Kt     puts the PI zero (Ki/Kp = B/J) on the plant pole
 * Values:
 *   J  = 3.8e-6 kg m^2   model estimate (Motor_Parameters.m), NOT measured
 *   B  = 1.45e-4 N m s   from H4b: Kt*iq = 0.0585*0.092 = 5.4 mN m holds
 *                        355 rpm = 37.2 rad/s; all friction treated as
 *                        viscous (the model's 4.5e-5 is 3x lower)
 *   Kt = 1.5 * 11 * 0.003545 = 0.0585 N m / A
 * Bandwidth 5 Hz (the model used 200 Hz): the speed signal is late. The
 * 20 ms filter alone costs atan(2pi*f*0.02) = 32 deg at 5 Hz, 51 deg at
 * 10 Hz; with the 5 ms window, 5 Hz leaves about 53 deg of phase margin.
 * If the real J is larger than assumed, the real bandwidth is lower (safe).
 * Runs every 5 ms, right after a new speed value.
 * Output iq limited to +-IQ_MAX; integrator anti-windup selected by aw_dyn.
 * rpm_ref is followed through a ramp (RPM_RAMP rpm/s) for smooth steps.    */
#define J_ROTOR   3.8e-6f    /* [kg m^2] assumed */
#define B_FRIC    1.45e-4f   /* [N m s/rad] from H4b */
#define KT        0.0585f    /* [N m/A] */
#define F_BW_W    5.0f       /* [Hz] speed-loop bandwidth */
#define RPM_TO_RADS  (TWO_PI / 60.0f)

volatile float rpm_ref    = 0.0f;         /* speed command [rpm] */
volatile float rpm_ramp   = 500.0f;       /* max change of the command [rpm/s] */
volatile float rpm_cmd    = 0.0f;         /* ramped command actually used [rpm] */
volatile float Kp_w = J_ROTOR * TWO_PI * F_BW_W / KT;   /* = 2.04e-3 A/(rad/s) */
volatile float Ki_w = B_FRIC  * TWO_PI * F_BW_W / KT;   /* = 0.0779  A/rad     */
volatile float IQ_MAX     = 0.3f;         /* [A] limit on the speed-loop output */

/* --- feed-forward (Stage I2) ----------------------------------------------
 * Feedback (PI) reacts to an error after it appears; feed-forward supplies
 * what is known to be needed before an error appears. The PI then only
 * corrects what the model gets wrong. Both are switchable live (0/1) so
 * their effect can be compared.
 *
 * ff_fric (speed loop): friction torque from the MEASURED friction model
 *   (I1 + H4b: T = T_c + B*w, T_c = 1.3 mN m, B = 1.1e-4 N m s/rad):
 *     iq_ff = (T_c*sign(rpm_cmd) + B*w_cmd) / Kt
 *   = 42 mA at 100 rpm, 62 mA at 200 rpm, 82 mA at 300 rpm.
 *   Aimed at the stick-slip at 100 rpm (iq collapsing after an overshoot).
 *
 * ff_emf (current loop): the speed terms of the dq voltage equations, as
 *   in the Simulink model (Controllers.c):
 *     vd_ff = -w_e*L*iq,   vq_ff = w_e*L*id + w_e*psi
 *   using the FILTERED speed omega_e (Stage H). The model differentiates
 *   theta every 50 us, which with this encoder gives ~1.2 V spikes; that is
 *   why it was left out in Stage G.                                        */
volatile uint8_t ff_fric = 0U;            /* 1 = friction feed-forward on */
volatile uint8_t ff_emf  = 0U;            /* 1 = back-EMF/decoupling FF on */
volatile float   Tc_ff   = 1.3e-3f;       /* [N m]  Coulomb friction (measured) */
volatile float   B_ff    = 1.1e-4f;       /* [N m s/rad] viscous (measured) */
volatile float   psi_ff  = 0.003545f;     /* [Wb] flux linkage (model value) */
volatile float   iq_ff   = 0.0f;          /* friction FF output [A] (for display) */
volatile float   iw_int  = 0.0f;          /* speed integrator [A] (for display) */
volatile float   iq_int  = 0.0f;          /* q-axis current integrator [V] (for display) */
volatile float iq_ref_w   = 0.0f;         /* speed-loop output = iq command [A] */
/* aw_dyn: speed-integrator anti-windup. 0 = Stage I (clamp to +-IQ_MAX on its
 * own), 1 = dynamic clamp to the room left by FF + P (added after F3, where
 * the static clamp let the integrator wind to 300 mA on top of 61 mA FF).   */
volatile uint8_t aw_dyn   = 1U;

/* --- inductance step test (ctrl_mode 0 only) --------------------------------
 * At standstill the motor seen along one fixed voltage direction is R and L in
 * series. A voltage step from V0 to V1 makes the current move exponentially
 * from I0 to I1 with tau = L / R:  i(t) = I1 + (I0 - I1) * exp(-t/tau).
 * Fitting tau and taking R_inc = (V1 - V0) / (I1 - I0) from the same capture
 * gives L = tau * R_inc. R_inc is the incremental resistance (what the
 * exponential actually sees); it leaves out constant voltage offsets such as
 * switch drops, which V/I would wrongly count as resistance.
 * Use: ctrl_mode 0, f_target 0, theta_e fixed, V_amp = V0 (rotor aligned),
 *      L_V1 = step target, then L_test = 1. The ISR records LT_PRE samples at
 *      V0, switches to L_V1, records the rest, then returns to V0 and main
 *      prints the capture (one line per 50 us sample).                       */
#define LT_N    200U                      /* samples = 10 ms (~15 tau if L = 2 mH) */
#define LT_PRE  10U                       /* samples before the step */
volatile uint8_t L_test = 0U;             /* 1 = start, 2 = capturing, 3 = ready to print */
volatile float   L_V1   = 2.0f;           /* [V] step target amplitude */
static float     lt_ia[LT_N], lt_ib[LT_N];
static uint32_t  lt_idx = 0U;
static float     lt_V0  = 0.0f;

/* --- inductance sine test (ctrl_mode 0 only) --------------------------------
 * V_amp = Z_Vdc + Z_Vac*sin(2 pi f t) along the fixed direction theta_e (the
 * rotor's d-axis after aligning; the DC part holds the rotor and keeps the
 * current away from zero). The current along theta_e is demodulated (lock-in)
 * over Z_N samples after Z_SETTLE samples:
 *   I_ac = 2/N * sqrt(S^2 + C^2),  S = sum i*sin, C = sum i*cos,  I_dc = sum i / N
 * |Z| = V_ac / I_ac = sqrt(R^2 + (w L)^2), so L = sqrt(|Z|^2 - R^2) / w.
 * Only the AMPLITUDE is used for L: the phase also contains the 1-2 sample
 * delay of the PWM update, which is as large as the L effect itself.
 * The 50 Hz point gives R (w L is negligible there), from the same run.
 * One Z_test = 1 runs all frequencies in Z_FREQ, 1 s each, then prints.      */
#define Z_SETTLE 2000U                    /* 0.1 s to settle before measuring */
#define Z_N      20000U                   /* 1 s: an integer number of cycles */
#define Z_NF     4U
static const float Z_FREQ[Z_NF] = { 50.0f, 1000.0f, 2000.0f, 3000.0f };
volatile uint8_t Z_test = 0U;             /* 1 = start, 2 = running, 3 = ready to print */
volatile float   Z_Vdc  = 1.0f;           /* [V] DC part */
volatile float   Z_Vac  = 0.5f;           /* [V] AC amplitude */
static float     z_idc[Z_NF], z_iac[Z_NF], z_ph[Z_NF];
static uint32_t  z_k = 0U, z_fi = 0U;
static float     z_S = 0.0f, z_C = 0.0f, z_D = 0.0f, z_arg = 0.0f, z_Vsave = 0.0f;

/* --- J-Scope live plot over RTT (channel 1) ---------------------------------
 * J-Scope (RTT mode) looks for an RTT up-channel named "JScope_<format>":
 * t4 = 32-bit timestamp in us (must be first), f4 = 32-bit float.
 * The ISR writes one packet {t, s1, s2, s3, s4} every js_div periods, so the
 * points sit exactly on the 50 us grid (HSS mode reads memory at random times
 * instead). NO_BLOCK_SKIP: if the PC falls behind, packets are dropped, the
 * ISR never waits. Text (channel 0) keeps working alongside.
 * js_sel chooses what s1..s4 are (units: A, V, rpm, rad):
 *   0: ia, ib, id, iq                  phase and dq currents
 *   1: iq_cmd, iq, vq, vd              current loop
 *   2: rpm_cmd, speed_rpm, iq_ref_w, iw_int   speed loop
 *   3: theta_e, theta_rot, ia, V_amp   angles / open-loop tests
 * js_div: 1 = 20 kHz, 4 = 5 kHz, 10 = 2 kHz (20 bytes per packet). Each
 * packet carries the average of the js_div samples since the last one.     */
#define JS_CH  1U
volatile uint8_t  js_sel = 0U;
volatile uint32_t js_div = 10U;
volatile uint32_t js_drop = 0U;           /* packets that did not fit (PC too slow) */
static uint8_t    js_buf[4096];
#pragma pack(push, 1)
typedef struct { uint32_t t_us; float s1, s2, s3, s4; } js_pkt_t;
#pragma pack(pop)

/* Read the latest encoder PWM frame from CAPTURE_0. Called every 50 us from
 * the ISR; a new frame arrives only every ~0.9 ms.
 *
 * The status of CAPTURE_GetPeriodDutyCycle is IGNORED on purpose: it relies
 * on the capture registers' "full" flags, which are cleared by every read.
 * The high time and the period are captured at different edges, so a
 * 20 kHz poll often finds only one flag set; requiring both made the read
 * fail more and more often until no frame was accepted at all (seen as
 * frames = 0). The registers always hold the latest captured values, so
 * they are used directly; a new frame is recognised by a change in value.
 * Returns 1 on a new frame.                                                 */
static uint8_t encoder_read(void) {
    static uint32_t last_period = 0U, last_high = 0U;
    uint32_t period = 0U, high = 0U;
    (void)CAPTURE_GetPeriodDutyCycle(&CAPTURE_0, &period, &high);
    if (period == 0U || high > period) {
        return 0U;                                   /* nothing valid yet */
    }
    if (period == last_period && high == last_high) {
        return 0U;                                   /* same frame as before */
    }
    last_period = period;
    last_high   = high;
    enc_frames++;
    enc_period = period;
    enc_high   = high;

    int32_t c = (int32_t)(((float)high / (float)period) * ENC_FRAME - ENC_HEADER + 0.5f);
    if (c < 0)    c = 0;
    if (c > 4095) c = 4095;

    /* Plausibility check (Stage H fix). Bad single readings were seen near
     * the 4095 -> 0 wrap (speed spikes of +787 / -315 rpm, i.e. jumps of
     * ~1500 counts). There the PWM has an extremely short high or low pulse,
     * which the capture can misread. A real rotor cannot jump far between
     * two frames: even 2000 rpm is 2000/60*4096/1100 = 124 counts per frame.
     * So a reading that differs from the last accepted one by more than
     * ENC_MAX_JUMP counts (wrapped) is rejected and the old angle is kept.
     * Re-sync: after ENC_MAX_REJECT rejections in a row the new value is
     * accepted anyway, so a wrong "last" value cannot lock the angle.      */
    {
        static int32_t  last_ok = -1;             /* -1: nothing accepted yet */
        static uint32_t n_rej = 0U;
        if (last_ok >= 0) {
            int32_t d = c - last_ok;
            if (d >  2047) d -= 4096;             /* shortest way round */
            if (d < -2048) d += 4096;
            if ((d > ENC_MAX_JUMP || d < -ENC_MAX_JUMP) && n_rej < ENC_MAX_REJECT) {
                n_rej++;
                enc_rejects++;
                return 0U;                        /* keep the previous angle */
            }
        }
        n_rej = 0U;
        last_ok = c;
    }
    enc_counts    = c;
    enc_mech_ddeg = ((uint32_t)c * 3600U) / 4096U;
    enc_elec_deg  = (((uint32_t)c * POLE_PAIRS) % 4096U) * 360U / 4096U;

    /* rotor electrical angle, wrapped to 0..2pi */
    float th = fmodf(-(float)c * ENC_RAD_PER_COUNT + ENC_OFFSET, TWO_PI);
    if (th < 0.0f) th += TWO_PI;
    theta_rot = th;
    return 1U;
}

static void delay_ms(uint32_t ms) {
    /* rough busy-wait at 144 MHz (good enough for debounce) */
    for (volatile uint32_t i = 0; i < ms * 24000U; i++) { }
}

/* phase voltage [V] -> PWM_CCU8 duty in 0.01 % units (0..10000) */
static uint32_t volt_to_duty(float v) {
    float d = 0.5f + v / VDC;
    if (d < DUTY_MIN) d = DUTY_MIN;
    if (d > DUTY_MAX) d = DUTY_MAX;
    return (uint32_t)(d * 10000.0f);
}

/* Called by the ADC app at the end of each scan (both currents converted) */
void Current_Sample_ISR(void) {
    static uint32_t cal_n = 0U;
    static float    cal_sum_a = 0.0f, cal_sum_b = 0.0f;
    static uint32_t peak_n = 0U;
    static float    pa_max = 0.0f, pa_min = 0.0f, pb_max = 0.0f, pb_min = 0.0f;
    static float    sq_a = 0.0f, sq_b = 0.0f;
    static uint32_t dq_n = 0U;
    static float    sum_id = 0.0f, sum_iq = 0.0f, sum_ia = 0.0f, sum_ib = 0.0f;
    static float    sum_vd = 0.0f, sum_vq = 0.0f;
    static float    int_d = 0.0f, int_q = 0.0f;   /* PI integrator states [V] */
    float c_th = 1.0f, s_th = 0.0f;               /* cos/sin of theta_rot     */

    isr_count++;

    /* ---- 1. read the currents ------------------------------------------- */
    ia_raw = ADC_MEASUREMENT_ADV_GetResult(&ADC_MEASUREMENT_ADV_0_Channel_A);
    ib_raw = ADC_MEASUREMENT_ADV_GetResult(&ADC_MEASUREMENT_ADV_0_Channel_B);

    /* Recalibration request from main (each time the driver is switched on):
     * restart the offset averaging. The driver is still off, so I = 0.     */
    if (cal_request) {
        cal_n = 0U;
        cal_sum_a = cal_sum_b = 0.0f;
        cal_done = 0U;
        cal_request = 0U;
    }

    if (!cal_done) {
        /* driver is off (at startup, or before each enable): average the
         * zero-current output of both sensors for 0.2 s                    */
        cal_sum_a += (float)ia_raw;
        cal_sum_b += (float)ib_raw;
        if (++cal_n >= CAL_SAMPLES) {
            ia_offset = cal_sum_a / (float)CAL_SAMPLES;
            ib_offset = cal_sum_b / (float)CAL_SAMPLES;
            cal_count++;
            cal_done  = 1U;
        }
    } else {
        /* currents and peaks only once the offsets are known */
        float counts_per_A = sens_V_per_A * ADC_COUNTS_PER_VOLT;
        ia = ((float)ia_raw - ia_offset) / counts_per_A;
        ib = ((float)ib_raw - ib_offset) / counts_per_A;
        ic = -ia - ib;

        /* peaks over one second (20000 samples) */
        if (ia > pa_max) pa_max = ia;
        if (ia < pa_min) pa_min = ia;
        if (ib > pb_max) pb_max = ib;
        if (ib < pb_min) pb_min = ib;

        /* overcurrent trip: driver off at once, stays off until the button */
        if (drv_on && (fabsf(ia) > I_trip || fabsf(ib) > I_trip || fabsf(ic) > I_trip)) {
            DIGITAL_IO_SetOutputLow(&D8_Enable_FOC_Board);
            drv_on = 0U;
            trip = 1U;
        }
        sq_a += ia * ia;
        sq_b += ib * ib;
        if (++peak_n >= 20000U) {
            ia_max = pa_max; ia_min = pa_min; ib_max = pb_max; ib_min = pb_min;
            ia_rms = sqrtf(sq_a / 20000.0f);
            ib_rms = sqrtf(sq_b / 20000.0f);
            pa_max = pa_min = pb_max = pb_min = 0.0f;
            sq_a = sq_b = 0.0f;
            peak_n = 0U;
        }
    }

    /* ---- 1b. rotor angle from the encoder (kept until a new frame) ------- */
    (void)encoder_read();

    /* ---- 1b'. speed estimate every 5 ms (see SPEED_N above) -------------- */
    {
        static uint32_t spd_n = 0U;
        static int32_t  spd_last = -1;            /* -1: no previous sample yet */
        if (++spd_n >= SPEED_N) {
            spd_n = 0U;
            int32_t c = enc_counts;
            if (spd_last < 0) spd_last = c;
            int32_t d = c - spd_last;             /* counts moved in 5 ms */
            if (d >  2047) d -= 4096;             /* crossed 4095 -> 0    */
            if (d < -2048) d += 4096;             /* crossed 0 -> 4095    */
            spd_last = c;
            speed_rpm_raw = -(float)d * RPM_PER_COUNT;   /* minus: see sign note */
            speed_rpm += SPEED_ALPHA * (speed_rpm_raw - speed_rpm);
            omega_e = speed_rpm * (TWO_PI / 60.0f) * (float)POLE_PAIRS;

            /* ---- 1b''. speed loop (ctrl_mode 2), every 5 ms -------------- */
            static float int_w = 0.0f;            /* integrator [A] */
            if (ctrl_mode == 2U && drv_on && cal_done) {
                /* ramp the command towards rpm_ref */
                float step_r = rpm_ramp * SPEED_T;
                if (rpm_cmd < rpm_ref - step_r)      rpm_cmd += step_r;
                else if (rpm_cmd > rpm_ref + step_r) rpm_cmd -= step_r;
                else                                 rpm_cmd  = rpm_ref;

                float ew = (rpm_cmd - speed_rpm) * RPM_TO_RADS;   /* [rad/s] */
                /* friction feed-forward from the ramped command (0 below 1 rpm,
                 * so it does not chatter around standstill)                 */
                float ff = 0.0f;
                if (ff_fric) {
                    float w_cmd = rpm_cmd * RPM_TO_RADS;
                    if (rpm_cmd >  1.0f) ff = ( Tc_ff + B_ff * w_cmd) / KT;
                    if (rpm_cmd < -1.0f) ff = (-Tc_ff + B_ff * w_cmd) / KT;
                }
                iq_ff = ff;

                float p_w = Kp_w * ew;
                int_w += Ki_w * SPEED_T * ew;
                if (aw_dyn) {
                    /* dynamic clamping: the integrator may only fill the room
                     * the output limit leaves after FF and P. Then it never
                     * stores more than the output can use, and has less to
                     * unwind after the load is released.                    */
                    float hi =  IQ_MAX - ff - p_w;  if (hi < 0.0f) hi = 0.0f;
                    float lo = -IQ_MAX - ff - p_w;  if (lo > 0.0f) lo = 0.0f;
                    if (int_w > hi) int_w = hi;
                    if (int_w < lo) int_w = lo;
                } else {
                    /* Stage I: integrator clamped on its own to +-IQ_MAX */
                    if (int_w >  IQ_MAX) int_w =  IQ_MAX;
                    if (int_w < -IQ_MAX) int_w = -IQ_MAX;
                }

                float iq_w = ff + p_w + int_w;
                if (iq_w >  IQ_MAX) iq_w =  IQ_MAX;
                if (iq_w < -IQ_MAX) iq_w = -IQ_MAX;
                iq_ref_w = iq_w;
            } else {
                /* not active: start clean next time, from the actual speed */
                int_w = 0.0f;
                iq_ref_w = 0.0f;
                iq_ff = 0.0f;
                rpm_cmd = speed_rpm;
            }
            iw_int = int_w;
        }
    }

    /* ---- 1c. Clarke + Park: id, iq (fed back when ctrl_mode = 1) --------
     * Clarke (amplitude-invariant, ia + ib + ic = 0):
     *   i_alpha = ia
     *   i_beta  = (ia + 2*ib) / sqrt(3)
     * Park with the measured rotor angle:
     *   id =  i_alpha*cos(th) + i_beta*sin(th)
     *   iq = -i_alpha*sin(th) + i_beta*cos(th)                              */
    if (cal_done) {
        c_th = cosf(theta_rot);
        s_th = sinf(theta_rot);
        i_alpha = ia;
        i_beta  = (ia + 2.0f * ib) * 0.57735027f;     /* 1/sqrt(3) */
        id =  i_alpha * c_th + i_beta * s_th;
        iq = -i_alpha * s_th + i_beta * c_th;

        sum_id += id;
        sum_iq += iq;
        sum_ia += ia;
        sum_ib += ib;
        sum_vd += vd;
        sum_vq += vq;
        if (++dq_n >= 2000U) {                        /* 100 ms average */
            id_avg = sum_id / 2000.0f;
            iq_avg = sum_iq / 2000.0f;
            ia_avg = sum_ia / 2000.0f;
            ib_avg = sum_ib / 2000.0f;
            vd_avg = sum_vd / 2000.0f;
            vq_avg = sum_vq / 2000.0f;
            sum_id = sum_iq = sum_ia = sum_ib = sum_vd = sum_vq = 0.0f;
            dq_n = 0U;
        }
    }

    float va, vb, vc;

    if (ctrl_mode == 0U) {
        /* ---- 2a. OPEN LOOP: imposed rotating voltage vector -------------- */
        float step = f_ramp * TS;
        if (f_elec < f_target - step)      f_elec += step;
        else if (f_elec > f_target + step) f_elec -= step;
        else                               f_elec  = f_target;

        theta_e += TWO_PI * f_elec * TS;
        if (theta_e >= TWO_PI) theta_e -= TWO_PI;
        if (theta_e < 0.0f)    theta_e += TWO_PI;

        /* inductance step test: the current sampled now answers the duty set
         * in the previous ISR, so the first sample after the change is at
         * about t = 0 and the response shows from the next one on.          */
        if (L_test == 1U && drv_on && cal_done) {
            lt_idx = 0U;
            lt_V0  = V_amp;
            L_test = 2U;
        }
        if (L_test == 2U) {
            lt_ia[lt_idx] = ia;
            lt_ib[lt_idx] = ib;
            lt_idx++;
            if (lt_idx == LT_PRE) V_amp = L_V1;          /* the step */
            if (lt_idx >= LT_N) { V_amp = lt_V0; L_test = 3U; }
        }

        /* inductance sine test (lock-in over 1 s per frequency) */
        if (Z_test == 1U && drv_on && cal_done) {
            z_fi = 0U; z_k = 0U; z_arg = 0.0f;
            z_S = z_C = z_D = 0.0f;
            z_Vsave = V_amp;
            Z_test = 2U;
        }
        if (Z_test == 2U) {
            float ce = cosf(theta_e), se = sinf(theta_e);
            float iv = ia * ce + (ia + 2.0f * ib) * 0.5773503f * se;  /* current along theta_e */
            float sn = sinf(z_arg), cs = cosf(z_arg);
            if (z_k >= Z_SETTLE) {
                z_S += iv * sn;
                z_C += iv * cs;
                z_D += iv;
            }
            V_amp = Z_Vdc + Z_Vac * sn;
            z_arg += TWO_PI * Z_FREQ[z_fi] * TS;
            if (z_arg >= TWO_PI) z_arg -= TWO_PI;
            z_k++;
            if (z_k >= Z_SETTLE + Z_N) {
                z_idc[z_fi] = z_D / (float)Z_N;
                z_iac[z_fi] = 2.0f / (float)Z_N * sqrtf(z_S * z_S + z_C * z_C);
                z_ph[z_fi]  = atan2f(z_C, z_S);       /* current vs voltage, incl. delay */
                z_fi++;
                z_k = 0U; z_arg = 0.0f; z_S = z_C = z_D = 0.0f;
                if (z_fi >= Z_NF) { V_amp = z_Vsave; Z_test = 3U; }
            }
        }

        va = V_amp * cosf(theta_e);
        vb = V_amp * cosf(theta_e - TWO_PI / 3.0f);
        vc = V_amp * cosf(theta_e + TWO_PI / 3.0f);
        vd = vq = 0.0f;
        int_d = int_q = 0.0f;              /* clean start when switching to 1 */
    } else {
        /* ---- 2b. CURRENT LOOP (FOC) --------------------------------------
         * Runs only with the driver on and fresh offsets; otherwise the PI
         * is held at zero so nothing winds up while the driver is off.     */
        if (drv_on && cal_done) {
            float lim = V_lim;
            if (lim > 6.0f) lim = 6.0f;    /* bus limit: duty = 0.5 + v/12 */

            /* PI per axis. Anti-windup: the integrator is clamped to +-lim */
            float ed = id_ref - id;
            /* iq command: set by hand (mode 1) or by the speed loop (mode 2) */
            float iq_cmd = (ctrl_mode == 2U) ? iq_ref_w : iq_ref;
            float eq = iq_cmd - iq;
            int_d += Ki_i * TS * ed;
            int_q += Ki_i * TS * eq;
            if (int_d >  lim) int_d =  lim;
            if (int_d < -lim) int_d = -lim;
            if (int_q >  lim) int_q =  lim;
            if (int_q < -lim) int_q = -lim;
            float vd_c = Kp_i * ed + int_d;
            float vq_c = Kp_i * eq + int_q;

            /* back-EMF / decoupling feed-forward (see ff_emf above) */
            if (ff_emf) {
                vd_c += -omega_e * L_PHASE * iq;
                vq_c +=  omega_e * L_PHASE * id + omega_e * psi_ff;
            }
            iq_int = int_q;

            /* limit the length of the voltage vector to lim, keep direction */
            float mag = sqrtf(vd_c * vd_c + vq_c * vq_c);
            if (mag > lim) {
                vd_c *= lim / mag;
                vq_c *= lim / mag;
            }
            vd = vd_c;
            vq = vq_c;
        } else {
            vd = vq = 0.0f;
            int_d = int_q = 0.0f;
        }

        /* inverse Park (rotor -> stator frame), same angle as the Park:
         *   v_alpha = vd*cos(th) - vq*sin(th)
         *   v_beta  = vd*sin(th) + vq*cos(th)
         * inverse Clarke (amplitude-invariant):
         *   va = v_alpha
         *   vb = -v_alpha/2 + (sqrt3/2)*v_beta
         *   vc = -v_alpha/2 - (sqrt3/2)*v_beta
         * Check: th = 0, vq = 0 -> va = vd, vb = vc = -vd/2, the same as the
         * open loop at theta_e = 0.                                         */
        float v_alpha = vd * c_th - vq * s_th;
        float v_beta  = vd * s_th + vq * c_th;
        va = v_alpha;
        vb = -0.5f * v_alpha + 0.8660254f * v_beta;
        vc = -0.5f * v_alpha - 0.8660254f * v_beta;
    }

    /* ---- 3. new duties (take effect at the next period match) ------------ */
    PWM_CCU8_SetDutyCycleSymmetric(&PWM_CCU8_0, XMC_CCU8_SLICE_COMPARE_CHANNEL_1, volt_to_duty(va));
    PWM_CCU8_SetDutyCycleSymmetric(&PWM_CCU8_0, XMC_CCU8_SLICE_COMPARE_CHANNEL_2, volt_to_duty(vb));
    PWM_CCU8_SetDutyCycleSymmetric(&PWM_CCU8_1, XMC_CCU8_SLICE_COMPARE_CHANNEL_1, volt_to_duty(vc));

    /* ---- 4. J-Scope packet (see js_sel above) -----------------------------
     * Every ISR the four signals are added up; every js_div ISRs their
     * AVERAGE is sent. Averaging (instead of sending every js_div-th sample)
     * cuts the white sensor noise by sqrt(js_div) and stops it folding into
     * the plot, at no cost in time resolution (one point per js_div anyway).
     * Exception js_sel 3: angles are sent as the last sample, because the
     * average across the 2pi -> 0 wrap would be meaningless.               */
    {
        static uint32_t js_n = 0U;
        static float a1 = 0.0f, a2 = 0.0f, a3 = 0.0f, a4 = 0.0f;
        float s1, s2, s3, s4;
        switch (js_sel) {
        case 1U:  s1 = (ctrl_mode == 2U) ? iq_ref_w : iq_ref;
                  s2 = iq; s3 = vq; s4 = vd;                         break;
        case 2U:  s1 = rpm_cmd; s2 = speed_rpm;
                  s3 = iq_ref_w; s4 = iw_int;                        break;
        case 3U:  s1 = theta_e; s2 = theta_rot; s3 = ia; s4 = V_amp; break;
        default:  s1 = ia; s2 = ib; s3 = id; s4 = iq;                break;
        }
        a1 += s1; a2 += s2; a3 += s3; a4 += s4;
        uint32_t div = (js_div == 0U) ? 1U : js_div;
        if (++js_n >= div) {
            float k = 1.0f / (float)js_n;
            js_pkt_t p;
            p.t_us = isr_count * 50U;
            if (js_sel == 3U) { p.s1 = s1; p.s2 = s2; p.s3 = a3 * k; p.s4 = s4; }
            else              { p.s1 = a1 * k; p.s2 = a2 * k; p.s3 = a3 * k; p.s4 = a4 * k; }
            js_n = 0U;
            a1 = a2 = a3 = a4 = 0.0f;
            if (SEGGER_RTT_WriteNoLock(JS_CH, &p, sizeof(p)) == 0U) js_drop++;
        }
    }
}

int main(void) {
    if (DAVE_Init() != DAVE_STATUS_SUCCESS) {
        while(1);
    }

    /* J-Scope channel (RTT channel 1): set up before the PWM starts the ISR,
     * which writes to it. */
    SEGGER_RTT_ConfigUpBuffer(JS_CH, "JScope_t4f4f4f4f4", js_buf, sizeof(js_buf),
                              SEGGER_RTT_MODE_NO_BLOCK_SKIP);

    /* PWM start also starts the period-match -> ADC trigger -> ISR chain */
    PWM_CCU8_Start(&PWM_CCU8_0);   /* CCU80 slice 2: P0.3 (A), P2.11 (B) */
    PWM_CCU8_Start(&PWM_CCU8_1);   /* CCU80 slice 1: P5.10 (C)           */

    CAPTURE_Start(&CAPTURE_0);     /* encoder PWM capture on P1.1        */

    SEGGER_RTT_WriteString(0, "\r\nStage I2: speed loop + feed-forward ff_fric/ff_emf (ctrl_mode 0 = open loop, 1 = FOC current loop, 2 = FOC speed loop)\r\n");
    SEGGER_RTT_WriteString(0, "counts th_rot[deg] th_e[deg] ia[mA] ib[mA] id[mA] iq[mA] vd[mV] vq[mV] rpm frames EN mode rej rpm_cmd ff(fric,emf,aw) iq_ff[mA] iw_int[mA] iq_int[mV]\r\n");
    uint32_t last_print = 0U;
    uint32_t last_frames = 0U;
    uint32_t last_rej = 0U;

    /* Driver stays OFF (P1.0 initial level Low) until the button is pressed.
     * The current offsets are calibrated during the first 0.2 s, while the
     * driver is off; the button is ignored until then. They are calibrated
     * again on every press that switches the driver on.
     * drv_on is shared with the ISR, which clears it on an overcurrent trip. */

    while(1) {
        if (trip) {
            trip = 0U;
            SEGGER_RTT_WriteString(0, "*** OVERCURRENT TRIP: driver off (press BUTTON2 to enable again) ***\r\n");
        }

        /* ---- print every 100 ms (2000 ISRs at 20 kHz) --------------------
         * SEGGER_RTT_printf has no %f: angles in degrees, currents in mA.
         * frames = new encoder frames in the last 100 ms (expect ~111).
         * rej = encoder readings rejected as implausible in the last 100 ms. */
        if ((uint32_t)(isr_count - last_print) >= 2000U) {
            last_print = isr_count;
            uint32_t fr = enc_frames;
            uint32_t rj = enc_rejects;
            SEGGER_RTT_printf(0, "%4d %3u %3u %5d %5d %5d %5d %5d %5d %5d %3u %u %u %u %5d %u%u%u %4d %4d %5d\r\n",
                (int)enc_counts,
                (unsigned)(theta_rot * 57.2958f),
                (unsigned)(theta_e * 57.2958f),
                (int)(ia_avg * 1000.0f),
                (int)(ib_avg * 1000.0f),
                (int)(id_avg * 1000.0f),
                (int)(iq_avg * 1000.0f),
                (int)(vd_avg * 1000.0f),
                (int)(vq_avg * 1000.0f),
                (int)speed_rpm,
                (unsigned)(fr - last_frames),
                (unsigned)drv_on,
                (unsigned)ctrl_mode,
                (unsigned)(rj - last_rej),
                (int)rpm_cmd,
                (unsigned)ff_fric, (unsigned)ff_emf, (unsigned)aw_dyn,
                (int)(iq_ff * 1000.0f),
                (int)(iw_int * 1000.0f),
                (int)(iq_int * 1000.0f));
            last_frames = fr;
            last_rej = rj;
        }

        /* ---- inductance step test: print the capture once ----------------
         * i_vec = current along the voltage direction theta_e:
         *   i_alpha = ia, i_beta = (ia + 2 ib)/sqrt3,
         *   i_vec = i_alpha cos(theta_e) + i_beta sin(theta_e)
         * 2 ms pause per line so the 1 KB RTT buffer never overflows.       */
        if (L_test == 3U) {
            float c = cosf(theta_e), s = sinf(theta_e);
            SEGGER_RTT_printf(0, "# L step test: V0 = %d mV, V1 = %d mV, theta_e = %u deg, Ts = 50 us, sample %u is at t = 0 (first after the step: next one)\r\n",
                (int)(lt_V0 * 1000.0f), (int)(L_V1 * 1000.0f),
                (unsigned)(theta_e * 57.2958f), (unsigned)LT_PRE);
            SEGGER_RTT_WriteString(0, "# k ia[mA] ib[mA] i_vec[mA]\r\n");
            for (uint32_t k = 0U; k < LT_N; k++) {
                float a = lt_ia[k], b = lt_ib[k];
                float iv = a * c + (a + 2.0f * b) * 0.5773503f * s;
                SEGGER_RTT_printf(0, "%3u %5d %5d %5d\r\n", (unsigned)k,
                    (int)(a * 1000.0f), (int)(b * 1000.0f), (int)(iv * 1000.0f));
                delay_ms(2);
            }
            SEGGER_RTT_WriteString(0, "# end of L step test\r\n");
            L_test = 0U;
        }

        /* ---- inductance sine test: print one line per frequency ----------
         * |Z| = V_ac / I_ac in milliohm; analysis (R from 50 Hz, L per
         * frequency, PWM staircase correction) is done afterwards.           */
        if (Z_test == 3U) {
            SEGGER_RTT_printf(0, "# Z sine test: Vdc = %d mV, Vac = %d mV, theta_e = %u deg, 1 s per frequency\r\n",
                (int)(Z_Vdc * 1000.0f), (int)(Z_Vac * 1000.0f), (unsigned)(theta_e * 57.2958f));
            SEGGER_RTT_WriteString(0, "# f[Hz] Idc[mA] Iac[0.1mA] phase[0.1deg] |Z|[mOhm]\r\n");
            for (uint32_t k = 0U; k < Z_NF; k++) {
                SEGGER_RTT_printf(0, "%5u %5d %6d %6d %6d\r\n",
                    (unsigned)Z_FREQ[k],
                    (int)(z_idc[k] * 1000.0f),
                    (int)(z_iac[k] * 10000.0f),
                    (int)(z_ph[k] * 572.958f),
                    (int)(Z_Vac / z_iac[k] * 1000.0f));
                delay_ms(2);
            }
            SEGGER_RTT_WriteString(0, "# end of Z sine test\r\n");
            Z_test = 0U;
        }

        /* BUTTON2 (P15.12) is active low: 0 = pressed */
        if (cal_done && DIGITAL_IO_GetInput(&Push_Button_To_Start) == 0U) {
            delay_ms(20);                                          /* debounce */
            if (DIGITAL_IO_GetInput(&Push_Button_To_Start) == 0U) {
                if (!drv_on) {                                     /* toggle   */
                    /* Recalibrate the current offsets first (driver still
                     * off, so the current is zero). The sensor zero can move
                     * between runs (warm-up, or a step in the sensors'
                     * 3.3 V supply), so a startup-only calibration is not
                     * enough. Takes 0.2 s.                                  */
                    cal_request = 1U;
                    while (cal_request) { }                        /* ISR has restarted the averaging */
                    while (!cal_done)   { }                        /* 0.2 s later: new offsets ready  */
                    f_elec = 0.0f;                                 /* start from standstill */
                    DIGITAL_IO_SetOutputHigh(&D8_Enable_FOC_Board);  /* DRV8313 ON  */
                    drv_on = 1U;                                   /* PI starts from zero */
                } else {
                    DIGITAL_IO_SetOutputLow(&D8_Enable_FOC_Board);   /* DRV8313 OFF */
                    drv_on = 0U;
                }
                while (DIGITAL_IO_GetInput(&Push_Button_To_Start) == 0U) { }  /* wait for release */
                delay_ms(20);                                      /* debounce release */
            }
        }
    }
}
