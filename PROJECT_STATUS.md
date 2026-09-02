# PMSM Field Oriented Control (FOC) — GM3506 / XMC4700

**Project Status:** ✅ **SIL/PIL CODE GENERATION VALIDATED** — MIL model restructured for clean controller isolation; Embedded Coder generates C code for ARM Cortex-M4 (XMC4700); PIL architecture established with UART blocking handshake; SIL and PIL test results confirm controller executes correctly on hardware
**Current Session:** [session_24-08-2026.md](session_24-08-2026.md) (MIL restructuring, SIL code generation, PIL architecture with XMC firmware, Park/Clarke simplification, SIL vs PIL validation)
**Last Updated:** 21-08-2026 ✅ **HARDWARE-SIMULATION FIDELITY ACHIEVED**

---

## Quick Summary

**Goal:** Design and implement triple-loop cascaded FOC for iPower GM3506 gimbal motor on XMC4700 microcontroller.

**Motor Specs (Locked):**
| Parameter | Value | Notes |
|-----------|-------|-------|
| Configuration | 24N/22P (P=11) | Gimbal-class high-Kv |
| Speed Constant | 141.4 RPM/V | @ 16V no-load |
| Flux Linkage | 0.00611 Wb | Derived from Kv |
| Phase Resistance | 5.6Ω | d-q equivalent: 8.4Ω (2/3 transform) |
| Phase Inductance | 2mH | d-q equivalent: 3mH |
| Rated Current | 1.0 A | Thermal limit |
| Operating Point | 2262 RPM @ 1A | MTPA control (id=0, iq=1A) |

**Voltage Budget (Locked):**
| Requirement | Calculation | Result |
|------------|-----------|--------|
| Operating Voltage | Vq=24.33V, Vd=-7.82V | Vmag = 25.54V |
| SVPWM (alt) | 25.54 × √3 × 1.15 | Vdc = 51V (15% higher efficiency) |
| Sine-Triangle (chosen) | 25.54 × 2 × 1.15 | **Vdc = 59V** ✅ |
| Controller Limit (Sine-Triangle) | Vdc/2 | **Vmax = 29.5V** |
| Voltage Circle | √(Vd² + Vq²) ≤ Vmax | ✅ Satisfied with 3.96V margin |

**Control Strategy (FINAL - Day 3 Model Validated, Day 9 Physics-Based Gains, Day 10 Dead Time Validated):**
- **Cascade:** Speed (2 kHz, 200 Hz BW) → Torque → Current (20 kHz, 2000 Hz BW)
- **Motor Parameters:** J=3.8e-6 kg·m², B=4.5e-5 N·m·s/rad (calculated from iFligh datasheet, [motor_parameters_derivation.md](motor_parameters_derivation.md))
- **Speed PI Gains:** Kp_speed = J×2π×200, Ki_speed = **B×2π×200 = 0.0565** (physics-based, no empirical multipliers)
- **Current PI Gains:** Kp_id=37.7, Ki_id=105,558 | Kp_iq=37.7, Ki_iq=105,558 (formula-based)
- **PWM Dead Time:** SR FlipFlop reconstruction (rising edge delayed, falling edge original), Tdead ≤ 100 ns (real hardware)
- **Anti-windup:** Mandatory (back-calculation or clamping)
- **Saturation:** Voltage circle enforcement before PWM modulation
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
| [session_15-04-2026.md](session_15-04-2026.md) | CCU8 PWM config: 20 kHz, 97.2 ns dead time, hardware verified | Complete |
| [session_16-04-2026.md](session_16-04-2026.md) | **MIL → SIL transition:** Controller extraction to MATLAB function, SIL validation with test graphs | ✅ Complete |
| [session_17-04-2026.md](session_17-04-2026.md) | **Embedded HIL firmware + Encoder:** FOC + motor + inverter in C, 20 kHz ISR, real encoder feedback integration | ✅ Complete |
| [session_19-04-2026.md](session_19-04-2026.md) | **Motor Control Hardware Validation:** Three critical bugs fixed (inverter timing, flux constant, display format) + dq→RYB coordinate transform tested via UART handshake + step-counter decoupling for deterministic sampling | ✅ Complete |
| [session_24-04-2026.md](session_24-04-2026.md) | **RTT Streaming Breakthrough:** Autonomous FOC data streaming to J-Scope + removed UART blocking + CSV integration + theta validation + inverter/PWM validation | ✅ Complete |
| [session_11_08_2026.md](session_11_08_2026.md) | **Stability Analysis:** Linearization + Bode/Nyquist/Nichols plots for all 3 control loops; PM/GM margins verified | ✅ Complete |
| [session_25-04-2026.md](session_25-04-2026.md) | **Motor Model Integration & Closed-Loop:** Motor model in firmware loop + CSV schema evolution + Generic plotter tools (MATLAB/Python) + Closed-loop FOC profiles + Firmware build resolution | ✅ Complete |
| [session_07-05-2026.md](session_07-05-2026.md) | **TLE9879 BLDC Shield Discovery:** Critical discovery — TLE9879QXA40 contains embedded ARM M3 + pre-programmed FOC + SPI-configurable (NOT dumb gate driver) | ✅ Complete |
| [session_10-08-2026.md](session_10-08-2026.md) | **Extended Kalman Filter (EKF) Design & Implementation:** State estimation from current measurements alone (i_α, i_β); α-β frame to avoid θ dependency; validates observability without encoder; robust to load transients; validated in SIL | ✅ Complete |
| [session_11_08_2026.md](session_11_08_2026.md) | **Closed-Loop Stability Analysis:** Linearization via loop breaks in Control System Designer; Bode/Nyquist/Nichols plots for Id/Iq/speed loops; Phase Margin 77.7° (current), 95.2° (speed); Gain Margin ~70 dB (current), >6 dB (speed); Sampling theorem validation (BW << Nyquist); 100× cascade frequency separation verified | ✅ Complete |
| [session_21-08-2026.md](session_21-08-2026.md) | **EKF Robustness & PWM-Synchronized Sampling:** Topic 1: EKF noise rejection with noisy ADC inputs (iq_estimate cleaner than raw measurements, no phase lag); Topic 2: PWM peak-triggered sampling (carrier > 0.99 detection, 20 kHz ISR behavior, hardware-simulation fidelity validation) | ✅ Complete |
| [session_24-08-2026.md](session_24-08-2026.md) | **MIL Model Restructuring for SIL/PIL:** Topic 1: Controller isolation with function call triggers (current 5e-5 s, speed 5e-4 s, Rate Transition block); Topic 2: SIL code generation (Embedded Coder, ARM Cortex-M target, MinGW setup); Topic 3: PIL architecture (UART blocking handshake, XMC4700 main.c implementation, float precision rationale); Topic 4: Park/Clarke algebraic matrix operations | ✅ Complete |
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
- File: [XMC4700/17_04_2026/foc_algorithm_xmc.c](XMC4700/17_04_2026/foc_algorithm_xmc.c)
- See function `foc_step()` — speed loop decimation at top of function
- Critical struct members: `speed_decimator`, `iq_ref_prev`, `te_ref_prev` in `FOCController`

**Lesson for Future Projects:**
Execution rate of embedded control functions is NOT inherited from block diagram rates. Must be verified explicitly and add decimation if needed. This is a common SIL→C porting pitfall.

---

## Key Decisions & Trade-offs

**1. Why Sine-Triangle instead of SVPWM?**
- Sine-Triangle simpler to implement on XMC4700
- 59V supply adequate for the application
- ✅ Selected for simplicity over cost savings

**2. Why Vdc = 59V (not 44.3V minimum)?**
- 44.3V is worst-case steady-state requirement
- Added 33% transient headroom → 59V (Sine-Triangle modulation)
- Accommodates load steps, PI integrator dynamics, measurement noise

**3. Why MTPA (id=0, iq=1A)?**
- Non-salient motor: id produces zero reluctance torque
- All 1A current should go to iq (torque production)
- Maximizes torque density below flux-weakening threshold

**4. Why 2/3 amplitude-invariant transform?**
- Preserves voltage magnitude: √(Vd²+Vq²) = Vpeak ✓
- Requires R_dq = 8.4Ω (not 5.6Ω phase resistance)
- Mandatory for correct PI gain derivation

---

## Milestones & Next Steps

**✅ Completed:**
- Motor parameter extraction from datasheet ✓
- Physics-based motor parameter calculation (J, B) ✓
- Code refactoring: Variable nomenclature standardization ✓
- Voltage budget analysis (Vdc=59V, Sine-Triangle) ✓
- PWM modulation comparison & selection ✓
- Control architecture design ✓
- Formula-based PI gain calculation ✓
- Stability margins verified (Bode/Nyquist/Nichols analysis) ✓
- Phase 1.1: Speed reference tracking with corrected J/B ✓
- Phase 1.2: Dead time insertion validation ✓
- **Phase 1.3: MIL → SIL transition (controller extraction)** ✓
- **Phase 1.4: SIL validation (MATLAB function with test graphs)** ✓
- **Phase 2: Embedded C port (FOC + motor + inverter models)** ✓
- **Phase 2.1: DAVE PWM integration (20 kHz ISR, telemetry, scenarios)** ✓
- **Phase 2.2: Encoder feedback integration (P1.1 CCU4 capture, real rotor angle)** ✓
- **Phase 2.3: Hardware validation (motor control bug fixes + coordinate transform testing)** ✓
- **Phase 3: Autonomous RTT streaming (removed UART blocking, text output)** ✓
- **Phase 4: Motor model integration (open-loop FOC on hardware)** ✓
- **Phase 5: CSV schema + plotter (16-column telemetry, MATLAB/Python tools)** ✓
- **Phase 6: Closed-loop FOC with speed profiles (speed PI + load torque + time-based profiles)** ✓
- **Phase 7: Firmware build & link resolution (profile.c integration, DAVE build system)** ✓
- **Phase 8: TLE9879 shield discovery (embedded FOC architecture + SPI config)** ✓
- **Phase 9: EKF observer implementation (state estimation from currents alone, α-β frame, SIL validation)** ✓
- **Phase 10: EKF robustness & PWM-synchronized sampling (noise rejection validated, hardware-simulation fidelity achieved)** ✓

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
- ✅ **EKF observer design** [session_10-08-2026.md](session_10-08-2026.md) — State estimation from currents alone; α-β frame; observability proven; SIL validated
- ✅ **Closed-loop stability analysis** [session_11_08_2026.md](session_11_08_2026.md) — Bode/Nyquist/Nichols linearization; PM/GM verified for all 3 loops; sampling theorem validated
- ✅ **EKF robustness & sampling validation** [session_21-08-2026.md](session_21-08-2026.md) — EKF noise rejection verified (iq_estimates substantially cleaner than noisy inputs, no phase lag); PWM-synchronized sampling implemented (peak detection threshold 0.99, hardware ISR behavior replicated); MATLAB simulation now matches real embedded FOC
- 🔄 **Next:** Firmware integration with EKF + synchronized sampling, parameter sensitivity sweeps (Lq/Rs/Vdc variations)

### XMC4700 Firmware (Embedded FOC Implementation)
- ✅ **Base firmware** [session_17-04-2026.md](session_17-04-2026.md) — FOC + motor model + PWM in C; 20 kHz ISR; real encoder feedback (CCU4 capture)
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
| [session_21-08-2026.md](session_21-08-2026.md) | EKF robustness (noisy inputs, iq_estimate validation) + PWM-synchronized sampling (peak detection threshold 0.99, hardware ISR replication, controller block timing) | ✅ Complete |
| [session_11_08_2026.md](session_11_08_2026.md) | Stability analysis: linearization setup, Bode/Nyquist/Nichols plots, PM/GM margins | ✅ Complete |
| [session_10-08-2026.md](session_10-08-2026.md) | EKF observer design (α-β frame, observability, SIL validation) | ✅ Complete |
| [simulation_basic_sil.slx](simulation_basic_sil.slx) | Full FOC system model with motor, controllers, inverter | ✅ Reference |
| [foc_algorithm_sil_16_04_26.m](foc_algorithm_sil_16_04_26.m) | FOC controller as MATLAB function (C-ready, used in SIL) | ✅ Reference |
| [Motor_Parameters.m](Motor_Parameters.m) | PI gain calculator (physics-based, Ts-aware) | ✅ Active |
| [motor_parameters_derivation.md](motor_parameters_derivation.md) | J & B calculation from datasheet | ✅ Reference |

**XMC4700 Firmware:**
| File | Purpose | Status |
|------|---------|--------|
| [XMC4700/17_04_2026/](XMC4700/17_04_2026/) | **Base firmware:** FOC + motor model + encoder + PWM (20 kHz ISR, real feedback) | ✅ Active |
| [XMC4700/25_04_2026/](XMC4700/25_04_2026/) | **Motor model integration:** Closed-loop control, RTT streaming, CSV telemetry | ✅ Active |
| [XMC4700/20_04_2026/](XMC4700/20_04_2026/) | SPWM integration project (debugging pwm_modulator_step) | 🔄 On hold |
| [XMC4700/12_04_2026/](XMC4700/12_04_2026/) | Encoder capture foundation (CCU4 config, SEGGER RTT debug setup) | ✅ Reference |

**Hardware & Validation:**
| File | Purpose | Status |
|------|---------|--------|
| [session_19-04-2026.md](session_19-04-2026.md) | Hardware validation: coordinate transforms, bug fixes, UART handshake | ✅ Complete |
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

**PI Gains (Current Loop, 2000Hz):**
$$K_p = L_{dq} \times 2\pi \times 2000 = 37.7$$
$$K_i = R_{dq} \times 2\pi \times 2000 = 105,595$$

**Voltage Circle Saturation:**
$$\sqrt{V_d^2 + V_q^2} \leq \frac{V_{dc}}{2} = 29.5V \quad \text{(Sine-Triangle)}$$

---

## How to Use This Repository

- **Firmware implementation ready?** Start here: [session_09-04-2026.md](session_09-04-2026.md) (physics-based gains, code refactored)
- **Want motor parameter derivation?** See [motor_parameters_derivation.md](motor_parameters_derivation.md) (hollow cylinder formula + power analysis)
- **Need architecture foundation?** Read [session_31-03-2026.md](session_31-03-2026.md) (motor specs, voltage budget, control design)
- **Full investigation history?** See [RIPPLE_MITIGATION_01-04-2026.md](RIPPLE_MITIGATION_01-04-2026.md) (all 6 attempted solutions)
- **Ready for validation?** Execute [TEST_VALIDATION_PLAN.md](TEST_VALIDATION_PLAN.md) (16 tests)

---

## Known Issues & Hardware Notes

**Motor (GM3506):**
- Has hollow shaft (unsuitable for direct load bearing) → requires bearing block + coupling
- Gimbal-class high-Kv motor (141.4 RPM/V)
- Rated for 1A continuous, 2262 RPM @ MTPA

**Simulation → Hardware Path:**
- Phase 1: Simulation validation (with corrected J/B parameters) — IN PROGRESS
- Phase 2: XMC4700 firmware implementation (gains TBD post-Phase 1.1 validation)
- Phase 3: Bearing block integration + 3-phase hardware test
- Phase 4: Production firmware deployment

**Architecture & Parameters Final Status:**
✅ Motor constants — LOCKED  
✅ Voltage budget — LOCKED  
✅ Transform convention — LOCKED (2/3 amplitude-invariant)  
✅ Control strategy — LOCKED (MTPA, cascade)  
✅ PI gains — LOCKED (verified with correct L_dq)  
✅ PWM modulation — SELECTED (Sine-Triangle @ 59V)  
✅ Saturation limits — DERIVED (Vmax=29.5V)
