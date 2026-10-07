# PMSM Field Oriented Control (FOC) — GM3506 / XMC4700

**Project Status:** ✅ **MIL → SIL → PIL VERIFIED** — controller isolated as the `Controllers` subsystem; Embedded Coder generates C code for an ARM Cortex-M target; in PIL the generated code runs on the XMC4700 (UART blocking handshake) while the motor, PWM and inverter stay in Simulink. Real-time execution on the motor is the next stage.
**Current Session:** [session_24-08-2026.md](session_24-08-2026.md) (MIL restructuring, SIL code generation, PIL architecture with XMC firmware, Park/Clarke simplification, SIL vs PIL validation)
**Last Updated:** 06-10-2026 — motor parameters corrected (λf with √3, R per phase), limits and stability analysis redone

---

## Quick Summary

**Goal:** Design and implement cascaded FOC (speed loop + d/q current loops) for the iPower GM3506 gimbal motor on the XMC4700 microcontroller.

**Motor Specs (Locked):**
| Parameter | Value | Notes |
|-----------|-------|-------|
| Configuration | 24N/22P (P=11) | Gimbal motor (low Kv) |
| Speed Constant | 141.4 RPM/V | 2262 rpm / 16 V no-load (datasheet 2149–2375 rpm); DC-supply = line-to-line referenced |
| Flux Linkage | 0.00355 Wb | λf = 60 / (2π·√3·pp·Kv) |
| Phase Resistance | 2.8 Ω | Datasheet 5.6 Ω is line-to-line (measured 5.7–5.8 Ω); per phase = ÷2, used directly in the dq model |
| Phase Inductance | 2 mH | Assumed (not on the datasheet); measure line-to-line ÷ 2 |
| Rated Current | 1.0 A | Datasheet load current; iq_ref limited to ±1 A |
| Torque Constant | 0.0586 Nm/A | Kt = 1.5·pp·λf; datasheet 600 g·cm at 1 A ≈ 0.059 Nm |
| Sizing Point | 2262 RPM @ 1 A | Datasheet no-load speed at 16 V, used for bus sizing; id = 0, iq = 1 A |

**Voltage Budget (Locked):**
| Requirement | Calculation | Result |
|------------|-----------|--------|
| Operating Voltage | Vq = R·iq + ωe·λf = 2.8 + 9.2 = 12.0 V; Vd = −ωe·L·iq = −5.2 V | Vmag = 13.1 V |
| SVPWM (alt) | 13.1 × √3 × 1.15 | Vdc ≈ 26 V |
| Sine-Triangle (chosen) | 13.1 × 2 × 1.15 | Vdc ≈ 30 V needed; **Vdc = 36 V** used for extra headroom ✅ |
| Controller Limit (Sine-Triangle) | Vdc/2 | **±18 V per axis** |
| Voltage Circle | √(Vd² + Vq²) ≤ 18 V | ✅ 13.1 V at the sizing point |

**Control Strategy (FINAL - Day 3 Model Validated, Day 9 Physics-Based Gains, Day 10 Dead Time Validated):**
- **Cascade:** Speed (2 kHz, 200 Hz BW) → torque request → iq_ref = Te / Kt → Current (20 kHz, 2000 Hz BW)
- **Motor Parameters:** J=3.8e-6 kg·m², B=4.5e-5 N·m·s/rad (calculated from iFligh datasheet, [motor_parameters_derivation.md](motor_parameters_derivation.md))
- **Speed PI Gains:** Kp_speed = J×2π×200, Ki_speed = **B×2π×200 = 0.0565** (physics-based, no empirical multipliers)
- **Current PI Gains:** Kp = L×2π×2000 = 25.13, Ki = R×2π×2000 = 35,186 (both axes; R = 2.8 Ω, L = 2 mH)
- **PWM Dead Time (model):** SR flip-flop reconstruction (rising edge delayed, falling edge original). XMC CCU8 configured separately to 14 counts (97.2 ns), not measured
- **Anti-windup:** Clamping on all PIs; speed-PI integrator limits symmetric
- **Saturation:** ±18 V per axis (current PIs), torque ±0.0586 Nm (speed PI), iq_ref ±1 A
- **Model:** Corrected causality (motor execution timing) + removed spurious output filters + dead time insertion validated
- **Variable Naming:** Explicit hierarchy: `current.Kp_id/Ki_id/Kp_iq/Ki_iq` and `speed.Kp_speed/Ki_speed`

---

## 🎯 Three Major Debugging Victories (The Real Story)

This project demonstrates **systematic root-cause analysis** at multiple abstraction levels. Not just one fix, but three separate discoveries:

### **Victory #1: Filter-Induced Phase Lag (Session 02 → Session 09)**
- **Problem Observed:** 150 Hz oscillation in speed and iq current
- **False Lead:** Added anti-aliasing filters thinking filtering would help
- **Root Cause Found:** Filters were adding unwanted phase lag; the oscillation was actually a *model artifact*, not a control tuning issue
- **Key Insight:** Don't treat symptoms without understanding root causes; more filtering doesn't fix structural problems
- **Result:** After removing spurious filters, "oscillation" disappeared because it was never a real control problem

### **Victory #2: Block Causality & Execution Order (Session 02 → Session 09)**
- **Problem Observed:** No amount of PI tuning fixed the oscillation
- **Root Cause Found:** Motor block executing LAST in the feedback loop (causal ordering wrong)
- **Impact:** Motor feedback was delayed one sample relative to control output → artificial second-order behavior
- **Key Insight:** Before you tune gains, verify the block diagram causality is correct
- **Result:** After reordering blocks, model became well-behaved; original "150 Hz oscillation problem" was purely a Simulink structure issue

### **Victory #3: Execution Rate Mismatch—Speed PI Decimation (Session 16 → Session 17)**
- **Problem Observed:** SIL validation showed 2-3 cycle damped oscillations during load transients  
- **False Lead:** Initial thought was PI gains too aggressive; tried Ki reduction (didn't work)
- **Root Cause Found:** Speed PI running at 20 kHz (function call rate) instead of 2 kHz (design assumption) → 10× timestep error on integrator
- **Key Insight:** MIL block rates are NOT inherited by SIL functions; you must add decimation explicitly
- **Result:** Added decimation counter; 4-5 oscillations → 1 small overshoot → clean settlement in < 0.1s (< 50% of previous)

---

## What These Three Victories Demonstrate

**For a Technical Hiring Manager:**

1. **Not a "Try Random Things" Engineer:** Each debugging session followed: observe → hypothesize → test → learn → fix
2. **Deep Understanding Across Levels:** Caught issues at model architecture (block order), algorithm implementation (decimation), and signal processing (filters)
3. **Systematic Thinking:** Rather than blame-shift ("bad gains," "bad filters"), investigated root causes at each layer
4. **Learns from Wrong Answers:** Session 02 tried filters first; later discovered that was wrong and adapted the approach
5. **Communicates Findings:** Each session documented not just the fix, but the investigation process and lessons learned

---

| Session | Focus | Status |
|---------|-------|--------|
| [session_31-03-2026.md](session_31-03-2026.md) | Project foundation: FOC architecture, motor specs, voltage budget, control design | Reference |
| [session_01-04-2026.md](session_01-04-2026.md) | Simulation validation (flawed model): FOC, PI gains, MTPA | Superseded |
| [session_02-04-2026.md](session_02-04-2026.md) | Speed controller debugging: 150 Hz oscillation, PI gain issue | Pending re-validation |
| [session_09-04-2026.md](session_09-04-2026.md) | Code refactoring: variable naming, current/speed loop gains | Complete |
| [session_10-04-2026.md](session_10-04-2026.md) | Dead time insertion (PWM safety), performance validation | Validated |
| [session_11-04-2026.md](session_11-04-2026.md) | 3D flange design: custom 3D-printable shaft coupling | Complete |
| [XMC4700/12_04_2026/12_04_2026_Session_CCU4_Capture_Breakthrough.md](XMC4700/12_04_2026/12_04_2026_Session_CCU4_Capture_Breakthrough.md) | Encoder capture breakthrough: CCU4 config, SEGGER RTT debug | Awaiting HW test |
| [XMC4700/13_04_2026/13_04_2026_Session_MATLAB_XMC_Integration_Planning.md](XMC4700/13_04_2026/13_04_2026_Session_MATLAB_XMC_Integration_Planning.md) | MATLAB-XMC integration planning: FOC via UART, architecture | Planning |
| [XMC4700/14_04_2026/14_04_26_HIL_to_RapidPrototyping.md](XMC4700/14_04_2026/14_04_26_HIL_to_RapidPrototyping.md) | HIL to rapid prototyping: abandoned UART, XMC-only control | Complete |
| [session_15-04-2026.md](session_15-04-2026.md) | CCU8 PWM config: 20 kHz, dead time set to 14 counts (97.2 ns); PWM output checked with PulseView | Complete |
| [session_16-04-2026.md](session_16-04-2026.md) | **MIL → SIL transition:** Controller extraction to MATLAB function, SIL validation with test graphs | ✅ Complete |
| [session_17-04-2026.md](session_17-04-2026.md) | **Embedded firmware with motor model:** hand-written FOC + motor model + inverter model in C on the XMC, 20 kHz ISR; encoder capture tested separately | ✅ Complete |
| [session_19-04-2026.md](session_19-04-2026.md) | **Firmware motor-model validation on the XMC (no real motor):** three bugs fixed (inverter timing, flux constant, display format) + dq→RYB transform tested via UART handshake + step-counter decoupling | ✅ Complete |
| [session_24-04-2026.md](session_24-04-2026.md) | **RTT Streaming Breakthrough:** Autonomous FOC data streaming to J-Scope + removed UART blocking + CSV integration + theta validation + inverter/PWM validation | ✅ Complete |
| [session_25-04-2026.md](session_25-04-2026.md) | **Motor Model Integration & Closed-Loop:** Motor model in firmware loop + CSV schema evolution + Generic plotter tools (MATLAB/Python) + Closed-loop FOC profiles + Firmware build resolution | ✅ Complete |
| [session_07-05-2026.md](session_07-05-2026.md) | **TLE9879 BLDC Shield Discovery:** Critical discovery — TLE9879QXA40 contains embedded ARM M3 + pre-programmed FOC + SPI-configurable (NOT dumb gate driver) | ✅ Complete |
| [session_10-08-2026.md](session_10-08-2026.md) | **Extended Kalman Filter (EKF) study:** angle and speed from currents (α-β frame), tested in SIL in parallel to the loop (not used for control); used the pre-correction λm, re-run pending | 🧪 Study |
| [session_11_08_2026.md](session_11_08_2026.md) | **Closed-Loop Stability Analysis (redone 06-10-2026):** Model Linearizer, Input Perturbation + Open-loop Output, each loop at its own sample time; Bode / Nyquist / pole-zero for id, iq and speed; PM 72.1° / GM 10.4 dB at 1.23e4 rad/s (current), PM 71.7° / GM 10.1 dB at 1.27e3 rad/s (speed); matches theory (71.7° / 10.1 dB); 10× cascade separation | ✅ Complete |
| [session_21-08-2026.md](session_21-08-2026.md) | **EKF noise study & PWM-Synchronized Sampling:** Topic 1: EKF with injected noise (SIL study); Topic 2: PWM peak-triggered sampling in simulation (carrier > 0.99 detection, current loop triggered as the XMC ISR will be) | ✅ Complete |
| [session_24-08-2026.md](session_24-08-2026.md) | **MIL Model Restructuring for SIL/PIL:** Topic 1: Controller isolation with function call triggers (current 5e-5 s, speed 5e-4 s, Rate Transition block); Topic 2: SIL code generation (Embedded Coder, ARM Cortex-M target, MinGW setup; SIL re-run 06-10-2026); Topic 3: PIL architecture (UART blocking handshake, XMC4700 main.c implementation, float precision rationale); Topic 4: Park/Clarke algebraic matrix operations | ✅ Complete |
| [motor_parameters_derivation.md](motor_parameters_derivation.md) | Motor parameters: physics-based J & B calculation | Reference |


## ⚠️ Critical Fix: Speed Controller Decimation (17-04-2026)

**Discovery Path:**
1. **Session 16:** SIL validation showed 2-3 cycle damped oscillations during load transients (oscillations acceptable < 5% but theoretically unexpected)
2. **Session 17:** Deep investigation revealed root cause — **execution rate mismatch** between MIL (2 kHz block) and SIL (20 kHz function call)
3. **Fix Applied:** Added decimation counter to speed PI controller:
   - Counter skips 9 cycles, executes only every 10th call (→ 2 kHz effective)
   - Holds `iq_ref` and `te_ref` during skip cycles
   - Ensures PI gains are correct (no 10× integrator error)

**Results After Fix (Verified in SIL):**
- ❌ Before: 4–5 oscillation cycles, -500 RPM transient settling 200+ ms, noisy response
- ✅ After: 1 small overshoot → clean settlement in **< 0.1 seconds**, zero oscillations, production-grade behavior

**Implementation in C Code:**
- File: `XMC4700/17_04_2026/foc_algorithm_xmc.c`
- See function `foc_step()` — speed loop decimation at top of function
- Critical struct members: `speed_decimator`, `iq_ref_prev`, `te_ref_prev` in `FOCController`

**Lesson for Future Projects:**
Execution rate of embedded control functions is NOT inherited from block diagram rates. Must be verified explicitly and add decimation if needed. This is a common SIL→C porting pitfall.

---

## Key Decisions & Trade-offs

**1. Why Sine-Triangle instead of SVPWM?**
- Simpler to implement and to reason about
- 36 V supply is adequate (≈30 V needed; SVPWM would need ≈26 V)
- ✅ Selected for simplicity

**2. Why Vdc = 36 V?**
- 13.1 V per phase needed at 2262 rpm, 1 A (sine-triangle → 2 × 13.1 V)
- 15% margin gives ≈30 V; 36 V gives ≈38% headroom for load steps and PI transients

**3. Why MTPA (id=0, iq=1A)?**
- Non-salient motor: id produces zero reluctance torque
- All 1A current should go to iq (torque production)
- Maximizes torque density below flux-weakening threshold

**4. Why 2/3 amplitude-invariant transform?**
- Preserves voltage magnitude: √(Vd²+Vq²) = Vpeak ✓
- R and L in the dq equations are the per-phase (star-equivalent) values; the 3/2 factor appears only in power and torque (Te = 1.5·pp·λf·iq)
- Flux linkage must be the per-phase peak, hence λf = Ke / (√3·pp) from a line-to-line Kv

---

## Milestones & Next Steps

**✅ Completed:**
- Motor parameter extraction from datasheet ✓
- Physics-based motor parameter calculation (J, B) ✓
- Code refactoring: Variable nomenclature standardization ✓
- Voltage budget analysis (Vdc = 36 V, Sine-Triangle) ✓
- PWM modulation comparison & selection ✓
- Control architecture design ✓
- Formula-based PI gain calculation ✓
- Stability margins verified (Bode/Nyquist/pole-zero; redone 06-10-2026) ✓
- Phase 1.1: Speed reference tracking with corrected J/B ✓
- Phase 1.2: Dead time insertion validation ✓
- **Phase 1.3: MIL → SIL transition (controller extraction)** ✓
- **Phase 1.4: SIL validation (MATLAB function with test graphs)** ✓
- **Phase 2: Embedded C port (FOC + motor model + inverter model on the XMC)** ✓
- **Phase 2.1: DAVE PWM integration (20 kHz ISR, telemetry, scenarios)** ✓
- **Phase 2.2: Encoder capture bring-up (P1.1 CCU4 capture)** ✓
- **Phase 2.3: Firmware validation with the motor model (bug fixes + coordinate transform testing)** ✓
- **Phase 3: Autonomous RTT streaming (removed UART blocking, text output)** ✓
- **Phase 4: Motor model integration (open-loop FOC with the motor model running on the XMC)** ✓
- **Phase 5: CSV schema + plotter (16-column telemetry, MATLAB/Python tools)** ✓
- **Phase 6: Closed-loop FOC with speed profiles on the XMC motor model (speed PI + load torque + time-based profiles)** ✓
- **Phase 7: Firmware build & link resolution (profile.c integration, DAVE build system)** ✓
- **Phase 8: TLE9879 shield discovery (embedded FOC architecture + SPI config)** ✓
- **Phase 9: EKF study (state estimation from currents, α-β frame, SIL; not in the loop)** ✓
- **Phase 10: EKF noise study & PWM-synchronized sampling in simulation** ✓
- **Phase 10.1: MIL restructuring, SIL and PIL with Embedded Coder (24-08-2026)** ✓
- **Phase 10.2: Motor-parameter correction (√3 flux, per-phase R), limits and stability analysis redone (06-10-2026)** ✓

**🔄 In Progress:**
- **Phase 11: Hardware architecture planning** (Post-TLE9879 discovery: master/slave architecture, EKF firmware integration)

**⏳ Upcoming:**
- Current sensors integration
- Bearing block integration + load test
- Production firmware deployment
- Future: Flux-weakening expansion

---

## Active Work Streams

### MATLAB/Simulink (Model Development & Validation)
- 🧪 **EKF study** [session_10-08-2026.md](session_10-08-2026.md) — State estimation from currents; α-β frame; SIL study in parallel to the loop; re-run with corrected λf pending
- ✅ **Closed-loop stability analysis** [session_11_08_2026.md](session_11_08_2026.md) — Bode/Nyquist/pole-zero; PM ≈ 72°, GM ≈ 10 dB for all 3 loops, matching theory
- ✅ **PWM-synchronized sampling** [session_21-08-2026.md](session_21-08-2026.md) — peak detection threshold 0.99; current loop triggered at the carrier peak as the XMC ISR will be (EKF noise study in the same session)
- 🔄 **Next:** Firmware integration with EKF + synchronized sampling, parameter sensitivity sweeps (Lq/Rs/Vdc variations)

### XMC4700 Firmware (Embedded FOC Implementation)
- ✅ **Base firmware** [session_17-04-2026.md](session_17-04-2026.md) — hand-written FOC + motor model + PWM in C; 20 kHz ISR; encoder capture (CCU4) tested separately
- ✅ **Motor model integration** [session_25-04-2026.md](session_25-04-2026.md) — Motor dynamics in firmware loop; RTT autonomous streaming; CSV 16-column telemetry
- 🔄 **Ongoing:** Closed-loop speed control refinement, load transient testing
- ⏳ **Blocked on:** Current sensors (ADC integration), hardware characterization

### Hardware Validation (Motor & System Testing)
- ✅ **Coordinate transform validation** [session_19-04-2026.md](session_19-04-2026.md) — dq↔abc math proven via UART handshake; inverter timing corrected; 3 critical bugs fixed
- ✅ **RTT streaming & telemetry** [session_24-04-2026.md](session_24-04-2026.md) — Autonomous data logging (no UART blocking); J-Scope integration; CSV export
- 🔄 **Ongoing:** Performance profiling under load, noise characterization
- ⏳ **Upcoming:** Bearing block integration, 3-phase current sensors

### Discovery & Architecture (Post-TLE9879)
- ✅ **TLE9879 embedded FOC discovery** [session_07-05-2026.md](session_07-05-2026.md) — Power shield contains ARM M3 with pre-programmed FOC; SPI-configurable
- 🔄 **Exploring:** Master/slave architecture implications, firmware integration strategy

---

## Working Files — Organized by Active Stream

**MATLAB/Simulink (Model):**
| File | Purpose | Status |
|------|---------|--------|
| [session_21-08-2026.md](session_21-08-2026.md) | EKF noise study + PWM-synchronized sampling (peak detection threshold 0.99, controller triggered at the carrier peak) | ✅ Complete |
| [session_11_08_2026.md](session_11_08_2026.md) | Stability analysis: Model Linearizer setup, Bode/Nyquist/pole-zero plots, PM/GM margins | ✅ Complete |
| [session_10-08-2026.md](session_10-08-2026.md) | EKF study (α-β frame, SIL; not in the loop) | 🧪 Study |
| [simulation_basic_sil.slx](simulation_basic_sil.slx) | Full FOC system model with motor, controllers, inverter | ✅ Reference |
| [foc_algorithm_sil_16_04_26.m](foc_algorithm_sil_16_04_26.m) | FOC controller as MATLAB function (C-ready, used in SIL) | ✅ Reference |
| [Motor_Parameters.m](Motor_Parameters.m) | PI gain calculator (physics-based, Ts-aware) | ✅ Active |
| [Motor_parameters_derivation.md](Motor_parameters_derivation.md) | J & B estimates from datasheet data | ✅ Reference |

**XMC4700 Firmware:**
| File | Purpose | Status |
|------|---------|--------|
| [XMC4700/24_08_2026/24_08_2026_PIL_IN_XMC/](XMC4700/24_08_2026/24_08_2026_PIL_IN_XMC/) | **PIL firmware:** main.c + generated Controllers.c (UART handshake) | ✅ Active |
| [XMC4700/17_04_2026/](XMC4700/17_04_2026/) | **April firmware:** hand-written FOC + motor model + PWM (20 kHz ISR); old constants (R 8.4 Ω, 48 V, λ 0.00614) | Reference |
| `XMC4700/25_04_2026/` | **Motor model integration:** Closed-loop control, RTT streaming, CSV telemetry | ✅ Active |
| [XMC4700/20_04_2026/](XMC4700/20_04_2026/) | SPWM integration project (debugging pwm_modulator_step) | 🔄 On hold |
| [XMC4700/12_04_2026/](XMC4700/12_04_2026/) | Encoder capture foundation (CCU4 config, SEGGER RTT debug setup) | ✅ Reference |

**Hardware & Validation:**
| File | Purpose | Status |
|------|---------|--------|
| [session_19-04-2026.md](session_19-04-2026.md) | Firmware motor-model validation: coordinate transforms, bug fixes, UART handshake | ✅ Complete |
| [session_24-04-2026.md](session_24-04-2026.md) | RTT streaming breakthrough: autonomous data logging, CSV integration | ✅ Complete |
| [dq_to_abc_stream_uart.m](dq_to_abc_stream_uart.m) | Real-time transform validation script (UART handshake, live plots) | ✅ Active |

**Reference & Foundation:**
| File | Purpose | Status |
|------|---------|--------|
| [session_31-03-2026.md](session_31-03-2026.md) | Project foundation: FOC architecture, motor specs, voltage budget | ✅ Reference |
| [session_09-04-2026.md](session_09-04-2026.md) | Code refactoring, physics-based motor parameters | ✅ Reference |
| [session_10-04-2026.md](session_10-04-2026.md) | Dead time insertion, SR FlipFlop validation | ✅ Reference |

---

## Quick Reference: Key Formulas

**Voltage Budget:**
$$V_{dc} = V_{required} \times 2 \times 1.15 \quad \text{(Sine-Triangle)}$$

**Electrical Frequency:**
$$\omega_e = \frac{n_{RPM} \times P \times \pi}{30}$$

**Flux Linkage (Kv line-to-line referenced):**
$$\lambda_f = \frac{60}{2\pi \sqrt{3}\, p_p K_v} = 3.55 \text{ mWb}$$

**PI Gains (Current Loop, 2000Hz):**
$$K_p = L \times 2\pi \times 2000 = 25.13$$
$$K_i = R \times 2\pi \times 2000 = 35{,}186$$

**Voltage Limit:**
$$|V_d|, |V_q| \leq \frac{V_{dc}}{2} = 18V \quad \text{(Sine-Triangle, per axis)}$$

---

## How to Use This Repository

- **PIL firmware?** Start here: [session_24-08-2026.md](session_24-08-2026.md) (SIL/PIL with Embedded Coder)
- **Want motor parameter derivation?** See [Motor_parameters_derivation.md](Motor_parameters_derivation.md) (hollow cylinder formula + power analysis)
- **Need architecture foundation?** Read [session_31-03-2026.md](session_31-03-2026.md) (motor specs, voltage budget, control design)
- **Ready for validation?** Execute [TEST_VALIDATION_PLAN.md](TEST_VALIDATION_PLAN.md) (16 tests)

---

## Known Issues & Hardware Notes

**Motor (GM3506):**
- Has hollow shaft (unsuitable for direct load bearing) → requires bearing block + coupling
- Gimbal motor, Kv ≈ 141 RPM/V (DC-supply referenced)
- Datasheet: 1 A load current at 12 V; 2262 RPM is the no-load speed at 16 V

**Simulation → Hardware Path:**
- Phase 1: Simulation MIL → SIL → PIL — ✅ done (PIL rebuild with corrected parameters pending)
- Phase 2: Real-time ISR on the XMC4700 with a PWM-driven power stage and current sensing — next
- Phase 3: Bearing block integration + 3-phase hardware test
- Phase 4: Production firmware deployment

**Architecture & Parameters Final Status:**
✅ Motor constants — λf = 3.55 mWb, Kt = 0.0586 Nm/A, R = 2.8 Ω; L, J, B still estimates  
✅ Voltage budget — 36 V bus (13.1 V needed per phase)  
✅ Transform convention — 2/3 amplitude-invariant, per-phase R and L  
✅ Control strategy — MTPA (id = 0), cascade  
✅ PI gains — pole-zero cancellation; margins ≈ 72° / 10 dB verified  
✅ PWM modulation — Sine-Triangle @ 36 V  
✅ Limits — ±18 V per axis, iq_ref ±1 A, torque ±0.0586 Nm
