# PMSM Field Oriented Control (FOC) — GM3506 / XMC4700

**Status:** ✅ **Verified MIL → SIL → PIL** — the controller is generated as C code with Embedded Coder (ARM Cortex-M target); in PIL it runs on the XMC4700 while the motor, PWM and inverter stay in Simulink. Real-time execution from a PWM interrupt on the motor is the next stage.
**Last Updated:** 06-10-2026

## What Is This?

A **Field Oriented Control (FOC)** project for the iPower GM3506 gimbal motor on an Infineon XMC4700 (ARM Cortex-M4). The controller is designed in MATLAB/Simulink from the motor equations, verified in simulation, generated as C code and verified on the microcontroller in processor-in-the-loop (PIL).

---

## 🎯 Key Achievements

**CONTROL DESIGN**
✅ **Cascaded PI control** — speed loop (runs at 2 kHz, 200 Hz bandwidth) produces the torque request; iq_ref = Te / Kt; d/q current loops (run at 20 kHz, 2 kHz bandwidth) with decoupling feed-forward and id_ref = 0
✅ **Gains from the plant model** — pole-zero cancellation: Kp = L·ωbw, Ki = R·ωbw (current); Kp = J·ωbw, Ki = B·ωbw (speed)
✅ **Stability verified** — linearised open loops (Bode, Nyquist, pole-zero): PM 72.1° / GM 10.4 dB at 1.23e4 rad/s (current), PM 71.7° / GM 10.1 dB at 1.27e3 rad/s (speed); matches the theoretical 71.7° / 10.1 dB for a loop sampled at ten times its bandwidth

**MOTOR MODEL**
✅ **Parameters from the iFlight datasheet** — λf = 3.55 mWb from Kv (line-to-line referenced, ÷√3), Kt = 0.0586 Nm/A (datasheet: 600 g·cm at 1 A), R = 2.8 Ω per phase (datasheet 5.6 Ω line-to-line; measured 5.7–5.8 Ω)
⚠️ **Estimated, not measured** — L = 2 mH (not on the datasheet), J and B (from geometry and the no-load power)

**EMBEDDED IMPLEMENTATION**
✅ **Embedded Coder: Simulink → C** — `Controllers` subsystem generated for an ARM Cortex-M target; SIL output matches MIL
✅ **PIL on the XMC4700** — `main.c` (project `PIL_IN_XMC`) receives `rpm_ref, id, iq, θ_mech` over UART, calls the generated `Controllers.c`, returns `Va, Vb, Vc`
✅ **PWM-synchronised sampling (simulation)** — currents sampled and the current loop triggered at the PWM carrier peak, as the XMC ISR will do

**HARDWARE BRING-UP (separate from this controller)**
✅ **XMC4700 peripherals** — CCU8 PWM at 20 kHz, CCU4 encoder capture, UART and RTT telemetry brought up in April firmware
✅ **Motor and power stage** — GM3506 spun on an Infineon TLE9879 shield from an Arduino Uno with Infineon's library (sensorless BEMF mode)

**PARALLEL STUDY (not in the control loop)**
🧪 **Extended Kalman Filter** — rotor angle and speed estimated from currents in the α-β frame, tested in SIL; to be re-run with the corrected motor parameters

---

## 🛠️ Tech Stack

| Layer | Technology | Status | Notes |
|-------|-----------|--------|-------|
| **Controller** | Embedded Coder C on ARM Cortex-M4 (XMC4700 @ 144 MHz) | ✅ PIL verified | Current loop every call (20 kHz simulation rate), speed loop every 10th call |
| **Motor model** | MATLAB/Simulink, base rate 1e-6 s | ✅ | dq electrical + mechanical dynamics |
| **PWM & inverter** | Simulink sine-triangle modulation | ✅ | 20 kHz carrier, 36 V bus, dead-time insertion (rising-edge delay, SR flip-flop) |
| **FOC algorithm** | Cascaded PI (speed → current) | ✅ | Limits: ±18 V per axis, iq_ref ±1 A, torque ±0.0586 Nm; clamping anti-windup |
| **PIL link** | UART, 115200 baud, blocking handshake | ✅ | 16 B each way; one exchange per 50 µs simulation step (~2.8 ms wall-clock each, so not real time) |
| **Stability analysis** | Model Linearizer (Input Perturbation + Open-loop Output) | ✅ | Each loop at its own sample time |
| **Motor** | iPower GM3506 (24N/22P, Kv ≈ 141 rpm/V) | — | Datasheet: 1 A load current, 600–1000 g·cm load torque at 12 V |

---

## 🏗️ Architecture: How PIL Works

The generated controller runs on the XMC4700; the motor physics stay in Simulink; they exchange one packet each way per controller step.

| Component | Location | Sample Time | Purpose |
|-----------|----------|-------------|----------|
| **Speed PI** | XMC4700 (`Controllers.c`) | 5e-4 s (2 kHz) | Speed reference → torque request → iq_ref |
| **Current PI (d, q)** | XMC4700 (`Controllers.c`) | 5e-5 s (20 kHz) | id, iq regulation → Va, Vb, Vc |
| **Motor model** | Simulink | 1e-6 s | Electrical and mechanical dynamics |
| **PWM & inverter** | Simulink | 1e-6 s | Sine-triangle modulation, dead time |
| **UART link** | Blocking handshake | Once per 5e-5 s simulation step | MATLAB → XMC: `rpm_ref, id_motor, iq_motor, theta_mech`; XMC → MATLAB: `Va, Vb, Vc, spare` |

Speed is computed inside the controller by differentiating θ. PIL verifies that the generated code computes correctly on the target CPU and compiler; it does not test real-time timing.

---

| Component | Status | Notes |
|-----------|--------|-------|
| Motor parameters | ✅ | Datasheet-based (Kv, R, Kt check); L, J, B estimated |
| FOC control architecture | ✅ | Cascaded PI, decoupling, saturation and anti-windup |
| MIL model | ✅ | Motor, PWM, inverter, carrier-peak sampling |
| SIL / PIL | ✅ | Embedded Coder; SIL regenerated 06-10-2026; PIL rebuild with corrected parameters pending |
| Stability analysis | ✅ | Bode / Nyquist / pole-zero for id, iq and speed loops |
| PWM-synchronised sampling | ✅ | In simulation |
| Encoder capture (CCU4) | 🟡 | Brought up in April firmware; not part of the FOC loop (θ comes from the motor model) |
| EKF | 🧪 | Parallel SIL study; not in the loop |
| Real-time ISR on the motor | ⏳ | Next stage: needs a PWM-driven power stage, current sensing, single-precision code |
| Current sensors | ⏳ | Upcoming |

---

## 📊 Validation Status

**MIL:** speed tracks the ramp under a 0–0.05 Nm load ramp; clean sinusoidal phase voltages; all loops converge without oscillation.

**SIL (06-10-2026):** generated C code in the simulation — same behaviour as MIL:
- ~1 RPM settled speed error at 0.05 Nm; ~15 RPM lag while the load ramps
- ~54 RPM overshoot on a 0.03 Nm load drop, back on the reference after ~0.3 s
- iq ≈ 0.95 A at full load (limit 1 A); id ≈ 0 ± 0.01 A

**PIL:** the controller runs on the XMC4700 with the plant in Simulink; stable, same trajectory as SIL. Differences are small and come from float32 packing over UART. Re-run with the corrected parameters pending.

## 🚀 How to Get Started

**1. Understand the design**
- [CONTROL_DESIGN_DECISIONS.md](CONTROL_DESIGN_DECISIONS.md) — why cascaded FOC, why these gains
- [MATHEMATICAL_FOUNDATION.md](MATHEMATICAL_FOUNDATION.md) — motor equations and PI gain derivation

**2. See how it is implemented**
- [IMPLEMENTATION_ARCHITECTURE.md](IMPLEMENTATION_ARCHITECTURE.md) — Simulink blocks → C code mapping

**3. Motor parameters**
- [Motor_parameters_derivation.md](Motor_parameters_derivation.md) — J and B estimates
- [Motor_Parameters.m](Motor_Parameters.m) — all parameters and gains

**4. Project status**
- [PROJECT_STATUS.md](PROJECT_STATUS.md) — specs, voltage budget, milestones

**5. Development log**
- [session_11_08_2026.md](session_11_08_2026.md) — stability analysis (Bode / Nyquist / pole-zero, method and theory)
- [session_21-08-2026.md](session_21-08-2026.md) — PWM-synchronised sampling (and EKF noise study)
- [session_24-08-2026.md](session_24-08-2026.md) — MIL restructuring, SIL code generation, PIL on the XMC4700
- [session_10-08-2026.md](session_10-08-2026.md) — EKF study (parallel, not in the loop)
- [session_19-04-2026.md](session_19-04-2026.md) — April firmware: FOC + motor **model** on the XMC (no real motor)
- Other session files — day-by-day development log

**6. Build & test**
- PIL firmware: `XMC4700/24_08_2026/24_08_2026_PIL_IN_XMC/`
- Main model: `simulation_basic.slx` (plant + `Controllers` subsystem)
- Stability model: `stability_analysis.slx`
