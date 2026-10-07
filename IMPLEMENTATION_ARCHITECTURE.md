# Implementation Architecture — PMSM FOC on XMC4700

**Purpose:** Document how FOC algorithm design (Simulink) translates to embedded C code (XMC4700). Shows parameter flow, block mappings, timing architecture, and anti-windup implementation.

> **Scope note (06-10-2026):** the C code quoted here is the **April hand-written firmware** (`XMC4700/foc_controller.c`), which ran with a motor model on the XMC. Its constants are outdated (see section 1). The current controller is the **Embedded Coder output `Controllers.c`**, verified in SIL and in PIL via `XMC4700/24_08_2026/24_08_2026_PIL_IN_XMC/main.c` — see [session_24-08-2026.md](session_24-08-2026.md). Neither has driven the real motor yet.

---

## Overview: MIL → SIL → Code Pipeline

```
Motor_Parameters.m (Physics-based gains & constants)
         ↓
  simulation_basic_sil.slx (Simulink model with discrete controllers)
         ↓
  foc_controller.c (XMC4700 embedded C implementation)
         ↓
  Hardware PWM @ 20 kHz (planned; not yet connected to the motor)
```

---

## 1. Parameter Flow: MATLAB → Simulink → Firmware

### Motor Parameters (Source: Motor_Parameters.m)

**MATLAB Definition:**
```matlab
motor.R_phase = 2.8;               % Phase resistance [Ω] (datasheet 5.6 Ω is line-to-line)
motor.L_phase = 0.002;             % Phase inductance [H] (assumed)
motor.lambda_f = Ke_total / (sqrt(3)*pp);  % = 0.00355 Wb
motor.pp = 11;                     % Pole pairs
motor.J_calc = 3.8e-6;             % Inertia [kg·m²]
motor.B_calc = 4.5e-5;             % Damping [N·m·s/rad]
```

**Simulink Use:**
- Motor model block: Continuous-time RL circuit (electrical) + mechanical dynamics
- Current PI gains: Computed from `L × 2π × f_bw` (bandwidth formula)
- Speed PI gains: Computed from `J × 2π × f_bw` and `B × 2π × f_bw`

**Firmware Implementation (foc_controller.c, April — outdated values):**

> These #defines are quoted as they stand in the April firmware and are **wrong** for the current design: R_DQ and L_DQ should be the per-phase 2.8 Ω and 2 mH (no 3/2 scaling), the flux linkage 0.00355 Wb, the current gains Kp = 25.13 / Ki = 35,186, and **KP_SPEED = 0.004775 (0.4763 is 100× too large)**.

```c
// Motor Parameters (locked from motor_constants.md)
#define MOTOR_R_DQ          8.4f     // d-q equivalent resistance [Ω]
#define MOTOR_L_DQ          0.003f   // d-q equivalent inductance [H]
#define MOTOR_FLUX_LINKAGE  0.00611f // λm [Wb]
#define MOTOR_P             11        // Pole pairs
#define MOTOR_TORQUE_CONST  (MOTOR_FLUX_LINKAGE * (3.0f/2.0f) * MOTOR_P)

// Control Gains (Physics-based from MATHEMATICAL_FOUNDATION.md)
#define BW_CURRENT   2000.0f  // Current loop bandwidth [Hz]
#define BW_SPEED     200.0f   // Speed loop bandwidth [Hz]

// Current PI Gains: Kp = L × 2π × f_bw
#define KP_ID        37.7f    // d-axis: 0.003 × 2π × 2000
#define KI_ID        105558.0f // d-axis integral: R × 2π × f_bw
#define KP_IQ        37.7f    // q-axis
#define KI_IQ        105558.0f

// Speed PI Gains: Kp = J × 2π × f_bw
#define KP_SPEED     0.4763f  // 3.8e-6 × 2π × 200
#define KI_SPEED     0.0565f  // 4.5e-5 × 2π × 200
```

**Traceability:**
- `Motor_Parameters.m` → Manual entry into `foc_controller.c` #defines
- Gain formulas: Derived once in MATLAB; locked as constants in firmware
- No empirical tuning; all gains are physics-derived

---

## 2. Block-by-Block Mapping: Simulink → C Functions

### Block 1: Current Measurement (ADC + Clarke Transform)

**Simulink Block:** `Clarke Transform` subsystem
- Input: Three-phase currents `ia`, `ib`, `ic`
- Output: `i_alpha`, `i_beta` (stationary frame)
- Formula: Amplitude-invariant, 2/3 scaling

**Firmware Implementation (foc_controller.c, lines 122–130):**
```c
// Clarke Transform (3-phase to 2-phase α-β)
// Amplitude-invariant, 2/3 scaling
AlphaBeta clarke_transform(float ia, float ib, float ic) {
    AlphaBeta result;
    
    result.alpha = (2.0f / 3.0f) * (ia - 0.5f * ib - 0.5f * ic);
    result.beta = (2.0f / 3.0f) * (0.866f * ib - 0.866f * ic);  // √3/2
    
    return result;
}
```

**Where Called:** Line 319 in `FOC_CurrentControl_20kHz()` ISR
```c
AlphaBeta i_ab = clarke_transform(i_a, i_b, 0.0f);
```
> **Bug in the April firmware:** passing `i_c = 0` gives wrong α/β values. With two measured phases use `i_c = -(i_a + i_b)`.

---

### Block 2: Coordinate Transformation (Park Transform)

**Simulink Block:** `Park Transform` subsystem
- Input: `i_alpha`, `i_beta` (stationary) + `theta_e` (encoder angle)
- Output: `i_d`, `i_q` (rotating d-q frame)
- Formula: Rotation matrix R(θ) = [cos(θ), sin(θ); -sin(θ), cos(θ)]

**Firmware Implementation (foc_controller.c, lines 141–155):**
```c
// Park Transform: α-β (stationary) → d-q (rotating frame)
DQ_Currents park_transform(AlphaBeta iab, float theta_e) {
    DQ_Currents result;
    
    float cos_theta = cos_f(theta_e);
    float sin_theta = sin_f(theta_e);
    
    // Magnitude-invariant transformation
    result.d = cos_theta * iab.alpha + sin_theta * iab.beta;
    result.q = -sin_theta * iab.alpha + cos_theta * iab.beta;
    
    return result;
}
```

**Where Called:** Line 321 in ISR
```c
DQ_Currents i_dq = park_transform(i_ab, theta_e);
```

---

### Block 3: Current PI Controller (Anti-Windup)

**Simulink Block:** Two discrete `PID Controller` blocks (d-axis and q-axis)
- Configuration: P + I (no derivative)
- Anti-windup: **Integral clamping** (back-calculation)
- Output saturation: `[-VMAX, +VMAX]`

**Simulink PI Block Settings:**
- Kp = 25.13, Ki = 35,186 (R = 2.8 Ω, L = 2 mH, 2 kHz bandwidth)
- Discrete: Sample time = 50 µs (20 kHz)
- Anti-windup action: Clamping
- Output limits: ±18 V (half of the 36 V supply)

**Firmware Implementation (foc_controller.c, lines 173–195):**
```c
// PI Controller (General Purpose)
typedef struct {
    float kp;            // Proportional gain
    float ki;            // Integral gain
    float integral;      // Integrator state [V·s]
    float error_prev;    // For derivative filtering (optional)
    float output_limit;  // Anti-windup saturation [V]
} PI_Controller;

float PI_Update(PI_Controller *pi, float error, float dt) {
    // Proportional term
    float p_term = pi->kp * error;
    
    // Integrate error
    pi->integral += pi->ki * error * dt;
    
    // *** ANTI-WINDUP: Clamp integral state ***
    pi->integral = clamp(pi->integral, -pi->output_limit, pi->output_limit);
    
    // Total output
    float output = p_term + pi->integral;
    
    // Hard clamp output
    output = clamp(output, -pi->output_limit, pi->output_limit);
    
    return output;
}
```

**Where Called:** Lines 324–327 in 20 kHz ISR
```c
float v_d = PI_Update(&foc.current.id, foc.motor.id_ref - i_dq.d, dt);
float v_q = PI_Update(&foc.current.iq, foc.motor.iq_ref - i_dq.q, dt);
```

**How Anti-Windup Works:**
1. Error fed into integrator: `integral += ki × error × dt`
2. **Integrator clamped BEFORE being added to output:** `clamp(integral, -limit, +limit)`
3. If saturation would occur, integrator stops accumulating
4. Result: no integrator wind-up, so recovery after saturation is fast (load steps still cause some overshoot: ~54 RPM on the 0.03 Nm load drop in SIL)


---

### Block 4: Voltage Saturation (Voltage Circle)

**Simulink Implementation (current model):** per-axis Saturation blocks, vd and vq each limited to ±18 V (Vdc/2), applied after the PI outputs and feed-forward, before inverse Park. A magnitude limit $\sqrt{v_d^2 + v_q^2} \leq V_{MAX}$ (as in the April firmware below) is the planned improvement.

**Firmware Implementation (foc_controller.c, lines 232–243):**
```c
// Voltage Circle Saturation (Anti-Overflow)
// Ensures √(Vd² + Vq²) ≤ VMAX before sending to PWM
DQ_Voltages saturate_voltage_circle(DQ_Voltages vdq) {
    float v_mag = sqrtf(vdq.d * vdq.d + vdq.q * vdq.q);
    
    if (v_mag > VMAX) {
        // Scale back proportionally
        float scale = VMAX / v_mag;
        vdq.d *= scale;
        vdq.q *= scale;
    }
    
    return vdq;
}
```

**Where Called:** Line 328 in ISR
```c
v_dq = saturate_voltage_circle(v_dq);
```

**Why This Matters:**
- Prevents over-modulation (PWM duty cycle > 100%)
- Maintains voltage vector magnitude within supply limit (36 V / 2)
- Ensures stable closed-loop response (no voltage clipping surprises)

---

### Block 5: Inverse Park Transform

**Simulink Block:** `Inverse Park Transform` subsystem
- Input: `vd`, `vq` (control outputs in d-q frame)
- Output: `v_alpha`, `v_beta` (back to stationary frame)
- Formula: Inverse rotation R(-θ)

**Firmware Implementation (foc_controller.c, lines 157–171):**
```c
// Inverse Park: d-q (rotating) → α-β (stationary)
AlphaBeta inverse_park_transform(DQ_Voltages vdq, float theta_e) {
    AlphaBeta result;
    
    float cos_theta = cos_f(theta_e);
    float sin_theta = sin_f(theta_e);
    
    result.alpha = cos_theta * vdq.d - sin_theta * vdq.q;
    result.beta = sin_theta * vdq.d + cos_theta * vdq.q;
    
    return result;
}
```

**Where Called:** Line 330 in ISR
```c
AlphaBeta v_ab = inverse_park_transform(v_dq, theta_e);
```

---

### Block 6: PWM Modulation (Sine-Triangle)

**Simulink Block:** Custom PWM modulation function
- Input: `v_alpha`, `v_beta` (voltage command)
- Output: Three-phase duty cycles `duty_u`, `duty_v`, `duty_w` [0–1]
- Method: Sine-triangle comparison (20 kHz carrier)

**Firmware Implementation (foc_controller.c, lines 198–227):**
```c
// Sine-Triangle PWM Modulation (3-phase)
PWM_Duties sine_triangle_modulation(AlphaBeta vab, float theta_e) {
    PWM_Duties duty;
    
    float v_mag = sqrtf(vab.alpha * vab.alpha + vab.beta * vab.beta);
    float phase_v = atan2f(vab.beta, vab.alpha);
    
    for (int phase = 0; phase < 3; phase++) {
        float phase_offset = (float)phase * 2.0f * 3.14159f / 3.0f;  // 0°, 120°, 240°
        float sine_ref = sinf(phase_v + phase_offset);
        
        float modulation_index = (v_mag / VMAX) * sine_ref;
        float duty_normalized = 0.5f + 0.5f * modulation_index;
        duty_normalized = clamp(duty_normalized, 0.0f, 1.0f);
        
        if (phase == 0) duty.duty_u = duty_normalized;
        else if (phase == 1) duty.duty_v = duty_normalized;
        else duty.duty_w = duty_normalized;
    }
    
    return duty;
}
```

**Where Called:** Line 331 in ISR
```c
PWM_Duties pwm_duty = sine_triangle_modulation(v_ab, theta_e);
```

---

## 3. Timing & Sampling Architecture

### Cascade Frequencies

| Loop | Rate | Period | Decimation | Rationale |
|------|------|--------|-----------|-----------|
| **PWM/Current** | 20 kHz | 50 µs | 1× | Electrical response (L/R ≈ 0.36 ms time constant) |
| **Speed** | 2 kHz | 500 µs | 10× | Mechanical response (inertia-limited; slower than current loop) |
| **Encoder** | 1 MHz | 1 µs | Capture brought up in April firmware; not used by the current loop | Hardware CCU4 capture |

**Cascade Separation (10:1):**
- Current loop (2 kHz bandwidth) responds with τ ≈ 80 µs
- Speed loop at 2 kHz sees quasi-steady response
- Decoupled design: tune current loop first (fast), then speed loop (slow)

### 20 kHz Current Control ISR

**Called:** Every PWM period (50 µs) via the CCU8 PWM interrupt

**Execution order** (lines 317–336 in foc_controller.c):
```
1. Clarke Transform         [50 µs total]
2. Park Transform           ├─ ~5 µs math
3. Current PI (×2)          ├─ ~3 µs per PI update
4. Voltage Saturation       ├─ ~2 µs sqrt
5. Inverse Park             ├─ ~5 µs trig
6. PWM Modulation           └─ ~10 µs sin/cos lookup
```

**Total ISR latency:** estimated < 20 µs (not measured; to be measured on hardware)

### 2 kHz Speed Control Loop

**Called:** Every 10 current cycles (500 µs)

**Implementation** (lines 345–360 in foc_controller.c):
```c
void FOC_SpeedControl_2kHz(float speed_measured) {
    float dt = 0.0005f;  // 500 µs
    
    float speed_error = foc.motor.speed_ref - speed_measured;
    float iq_ref_new = PI_Update(&foc.speed.speed, speed_error, dt);
    
    foc.motor.iq_ref = clamp(iq_ref_new, 0.0f, MOTOR_I_RATED);  // NOTE: lower bound 0 allows no braking; current model uses ±1 A
    foc.motor.id_ref = 0.0f;  // MTPA for non-salient motor
}
```

**Speed gains** (line 56–58):
- `Kp = 0.004775` [N·m·s/rad] = J × 2π × f_bw (the April file has 0.4763, 100× too large)
- `Ki = 0.0565` [N·m/rad] = B × 2π × f_bw
- The current model's speed PI outputs a torque request (±0.0586 Nm); iq_ref = Te / Kt, limited to ±1 A

---

## 4. Data Flow Diagram

```
┌─────────────────────────────────────────────────────────┐
│                     XMC4700 (20 kHz ISR)                 │
└─────────────────────────────────────────────────────────┘
          ↓
   1. Read Currents (ADC)
      i_a, i_b → Clarke Transform
          ↓
   2. Clarke: 3-phase → α-β (stationary frame)
          ↓
   3. Park: α-β + θ → i_d, i_q (rotating frame)
          ↓
   4. Current PI Control (Anti-Windup Inside)
      error_d = i_d_ref - i_d → v_d
      error_q = i_q_ref - i_q → v_q
          ↓
   5. Voltage Circle Saturation
      √(v_d² + v_q²) ≤ V_MAX
          ↓
   6. Inverse Park: v_d, v_q + θ → v_α, v_β (stationary)
          ↓
   7. Sine-Triangle PWM Modulation
      v_α, v_β → duty_u, duty_v, duty_w
          ↓
   8. Update PWM Registers (CCU8)
          ↓
   ┌─────────────────────────────────────────────────────────┐
   │           Motor (Electrical + Mechanical)               │
   │   ṡ(iα,iβ) = -R/L·i + λ/L·ω·sin(θ) + V/L              │
   │   ω̇ = τ_e/J - B/J·ω                                   │
   └─────────────────────────────────────────────────────────┘
          ↓
   Encoder (Angle Feedback)
   θ ← CCU4 Hardware Capture @ 1 MHz
          ↓
   Every 10 cycles (2 kHz):
   Speed PI: speed_error → iq_ref
```

---

## 5. Validation & Traceability

### MIL-to-SIL Equivalence

**Simulink Discrete Controller (20 kHz):**
```
Euler integration: x_next = x + dx/dt × Ts
PI output: v = Kp×e + integral(Ki×e)
```

**Firmware Implementation (foc_controller.c):**
```c
pi->integral += pi->ki * error * dt;  // Euler step
float output = pi->kp * error + pi->integral;  // PI output
```

**Validation:** SIL (generated `Controllers.c`) matches MIL; the April hand-written firmware was not compared numerically with the model.

### SIL Validation Results

**Session 16-04-2026: Initial MIL → SIL Transition**
- Ramp test (0→1700 RPM with load disturbance, April parameters): Speed loop responds smoothly
- Load dip test (sudden torque reduction): Anti-windup prevents overshoot
- Disturbance rejection: Error settles within 200 ms

See: [session_16-04-2026.md](session_16-04-2026.md#sil-output-graphs) for plots

**Session 17-04-2026: Decimation Fix**
- Identified execution rate mismatch: SIL MATLAB function called at 20 kHz but PI gains assumed 2 kHz
- Fix: Added decimation counter to run speed loop only every 10 cycles
- Result: Eliminated artificial oscillations, achieved first-order behavior

See: [session_17-04-2026.md](session_17-04-2026.md#sil-oscillation-investigation--decimation-fix-17-04-2026-discovery) for before/after plots

**Session 18-04-2026: Final Validation**
- Applied KP correction for speed loop (0.0477 → 0.0566)
- Final test results: Clean first-order exponential response, no oscillations
- Decimation + corrected gain: simulation behaviour as designed (motor model only, not hardware)

See: [session_18-04-2026.md](session_18-04-2026.md#test-results) for final validation plots

---

## 6. Key Implementation Details

### Why Anti-Windup Matters

**Without anti-windup (naive integrator):**
1. Load step → large error
2. PI integrates for several cycles
3. Integrator "winds up" to large value
4. When error reverses, integrator takes time to unwind
5. Result: Overshoot, oscillation

**With integral clamping (current implementation):**
1. Load step → large error
2. PI integrates, but output is clamped at ±VMAX
3. Integrator stops accumulating when saturation reached
4. No wind-up; overshoot comes only from the loop dynamics, not from a saturated integrator

**Code (line 189 in foc_controller.c):**
```c
pi->integral = clamp(pi->integral, -pi->output_limit, pi->output_limit);
```

### Why Voltage Circle Saturation Matters

**Problem:** If both v_d and v_q are large, their vector magnitude exceeds supply voltage

**Solution:** Scale back proportionally to maintain direction but reduce magnitude

```c
float scale = VMAX / v_mag;
vdq.d *= scale;  vdq.q *= scale;
```

Result: Stable PWM modulation even under heavy transients

---

## 7. Simulink Model Location

**File:** [simulation_basic.slx](simulation_basic.slx) (current main model; [simulation_basic_sil.slx](simulation_basic_sil.slx) is the April SIL model)

**Key Subsystems:**
- `FOC_Controller_dq` — d-q current control (PI blocks, saturation)
- `Motor_Model` — Continuous-time RL + mechanical dynamics
- `Clarke_Park_Transforms` — Coordinate transforms
- `PWM_Modulation` — Sine-triangle modulation (SIL)

**Block Configuration:**
- Solver: Fixed-step, base rate 1e-6 s
- Controller blocks: 50 µs (current) or 500 µs (speed), function-call triggered
- Motor model: Continuous (for MIL validation)

---

## 8. Firmware Location

**File:** [foc_controller.c](XMC4700/foc_controller.c) (April, outdated constants) · current: [PIL_IN_XMC](XMC4700/24_08_2026/24_08_2026_PIL_IN_XMC/)

**Entry Points:**
- `FOC_CurrentControl_20kHz()` — Called every PWM period (line 317)
- `FOC_SpeedControl_2kHz()` — Called every 10 cycles (line 345)
- `FOC_Initialize()` — Setup function (line 362)

---

## Summary

| Aspect | Simulink | Firmware | Notes |
|--------|----------|----------|-------|
| **Coordinates** | Continuous (MIL) | Discrete 20 kHz (SIL/ERT) | Motor model continuous; controllers discrete |
| **Clarke Transform** | Subsystem block | `clarke_transform()` function | Identical math; 2/3 scaling |
| **Park Transform** | Subsystem block | `park_transform()` function | Rotation matrix; magnitude-preserving |
| **PI Control** | `PID Controller` block | `PI_Update()` function | Integral clamping for anti-windup |
| **Voltage Saturation** | Per-axis `Saturation` (±18 V) | `saturate_voltage_circle()` | Firmware uses the magnitude limit |
| **PWM Modulation** | Custom function | `sine_triangle_modulation()` | Sine-triangle comparison @ 20 kHz |
| **Anti-Windup** | Built-in PID block option | Explicit clamping (line 189) | Prevents integrator windup on saturation |
| **Sampling Rates** | 50 µs (current), 500 µs (speed) | Same; 20 kHz ISR, 2 kHz decimation | Cascade with 10:1 separation |

---

**Last Updated:** 06-10-2026

**Cross-References:**
- [MATHEMATICAL_FOUNDATION.md](MATHEMATICAL_FOUNDATION.md) — Equations & gain derivation
- [CONTROL_DESIGN_DECISIONS.md](CONTROL_DESIGN_DECISIONS.md) — Why these choices?
- [Motor_Parameters.m](Motor_Parameters.m) — Parameter source
- [simulation_basic.slx](simulation_basic.slx) — Simulink model
- [session_24-08-2026.md](session_24-08-2026.md) — SIL/PIL results
