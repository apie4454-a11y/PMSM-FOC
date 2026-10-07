# Corrections Register — 05-10-2026

What has to change in this folder after the 05-10-2026 review: the flux-linkage (√3) fix, the 36 V bus, the 0.05 Nm load and the re-done stability analysis. It also lists claims in the docs that the project does not support yet.

**Project scope as it stands:** MIL → SIL → PIL complete. In PIL the generated `Controllers.c` runs on the XMC4700 while the motor, PWM and inverter stay in Simulink. The controller has **not** run from a PWM interrupt on the real motor. The EKF was built and tested **in parallel** and is **not** in the control loop. The rotor angle comes from the motor model (ideal sensor).

**Status (updated 06-10-2026):** each item has a **Status** column or line: ✅ Done · 🟡 Partly done · ⬜ Open · ⏸ Deferred · 🗑 Removed.

**Where it stands (06-10-2026):**

- ✅ Sections 3–6 done, except the items below.
- ✅ PIL rebuilt 07-10 with the corrected controller; matches SIL (load-drop overshoot ~57 vs ~54 RPM). 🟡 New PIL plot still to be exported (section 2).
- ⬜ Open: the measurements and checks in section 7, the April firmware `.c` constants (left as history).
- ⏸ Deferred until the EKF re-run: `session_10-08`, `session_21-08`, EKF Q/R values.

Sections:

1. Model and code changes (do before re-simulating)
2. Re-simulation and images to replace
3. Final reference values (use these everywhere)
4. Corrections per living document (file + line)
5. Claims to remove or reword (hardware, ISR, EKF, validation)
6. Historical session logs (leave text, add a banner)
7. Checks still open

---

## 1. Model and code changes (do before re-simulating)

| # | Where | Change | Why | Status |
|---|---|---|---|---|
| 1.1 | Simulink plant: `max_flux` block | Constant `1` → `sqrt(3)` (done) | Kv is line-to-line peak; dq model needs per-phase peak | ✅ Done |
| 1.2 | **Simulink `Controllers` subsystem: its own `max_flux` (`<S2>/Divide1`)** | Same √3 change, or feed it from `motor.lambda_f` (**done 06-10: √3 added**) | The generated code still holds `max_flux = 0.0061394` (`Controllers_ert_rtw/Controllers_data.c` line 21). The controller uses it for the back-EMF feed-forward (ωe·λf) **and** for Kt in `iq_ref = Te_req / Kt` (`Controllers.c` line 246). With the old value the feed-forward over-compensates back-EMF by 1.73× and the speed loop gain is 0.58× of design | ✅ Done |
| 1.3 | `Controllers` subsystem: current-loop limits | ±29.5 V → ±18 V (= Vdc/2) on both the d/q saturations and the PI internal limits | Generated code still has ±29.5 V (`Controllers.c` lines 223–228, 259–268, 325–328) | ✅ Done |
| 1.4 | `Controllers` subsystem: speed-loop output | Add an explicit current limit, iq_ref ∈ [−1, +1] A (or set the torque limit to Kt × 1 A = 0.0586 Nm) (**done 06-10: iq_ref ±1 A and torque ±0.0586 Nm**) | Today's "1 A limit" is really the 0.1 Nm torque limit ÷ the old Kt (0.1013) ≈ 0.99 A. Once 1.2 is done, 0.1 Nm allows 1.7 A, above the 1 A rating | ✅ Done |
| 1.5 | `Controllers` subsystem: torque saturation | Make symmetric (currently +0.1 / −0.05 Nm, `Controllers.c` lines 411–434) (**done 06-10: ±0.0586 Nm; speed-PI integrator limits [0, 0.1] made symmetric in `stability_analysis` — confirm the same in the main model**) | Asymmetric braking limit; also keep anti-windup consistent | ✅ Done |
| 1.6 | `Motor_Parameters.m` line 31 | `lambda_f = Ke_total / (sqrt(3)*pp)` (done) | — | ✅ Done |
| 1.7 | `Motor_Parameters.m` line 81 | `Vdc = 36` (done). **Open:** fix comment: "SVPWM minimum…" → "Sine-triangle: 2 × 15.7 V × 1.15" | Comment names the wrong modulation | ✅ Done 06-10 |
| 1.8 | `Motor_Parameters.m` line 3 | "Source: User measurements" → "Source: iFlight datasheet + estimates (L assumed, J/B estimated)" | R from datasheet; L not on datasheet; J/B estimated | ✅ Done 06-10 |
| 1.9 | `Motor_Parameters.m` lines 55, 61, 111 | Remove "7 second settling" comments; fix "mass ~22 g (30% of 72 g)" (datasheet: 64 g) | See section 4, `Motor_parameters_derivation.md` | ✅ Done 06-10 |
| 1.10 | `Motor_Parameters.m` line 128 | `Kv: %d` → `Kv: %.1f` | 141.4 is not an integer | ✅ Done 06-10 |
| 1.11 | Regenerate code | Rebuild `Controllers` (SIL), copy the new `Controllers.c/.h/_data.c` into `XMC4700/24_08_2026/24_08_2026_PIL_IN_XMC/`, rebuild PIL (**SIL regenerated and re-run 06-10; PIL copy + rebuild still open**) | Both generated copies (26-08 and 25-08) hold the old flux and limits | ✅ Done 07-10 (DAVE now links `Controllers_ert_rtw/` directly; PIL re-run matches SIL) |
| 1.12 | Code generation settings (before any real-time use) | Generate **single precision** (`real_T` → `float`) | Cortex-M4F has a single-precision FPU; doubles run in software and will not fit a 50 µs ISR | ⏸ Not needed now (PIL works in double); revisit before real-time use |
| 1.13 | `stability_analysis.slx` | Save the fixed version: d-axis error uses `[id_motor]`; speed loop closed through ω → `60/(2*pi)` → summation; Loop Transfer points (**done 06-10**, using Input Perturbation + Open-loop Output) | Analysis model had `[iq_motor]` on the d-axis and an open speed loop | ✅ Done |

---

## 2. Re-simulation and images to replace

Re-run with: λf = 3.55 mWb in plant **and** controller, Vdc = 36 V, ±18 V limits, 1 A current limit, load ramp to 0.05 Nm then step to 0.02 Nm at 1.3 s.

| Image (in `images/`) | Used in | Action | Status |
|---|---|---|---|
| `24_08_26_SIL_Output_1.png` | session_24-08, deck, PDF | Re-exported 06-10 after regenerating code | ✅ Done |
| `24_08_26_PIL_Output_1.png` | session_24-08 | Re-export after PIL rebuild | 🟡 PIL re-run done 07-10; export of the new plot pending |
| New: speed / speed error / iq / load plots from MIL | deck slide 8, results docs | Export (post-fix: ~1 RPM settled, ~15 RPM lag during load ramp, ~54 RPM overshoot, ~0.3 s recovery) | 🗑 Not needed (was for the deliverables) |
| `11_08_26_id_loop_bode_plot.png`, `11_08_26_iq_loop_bode_plot.png`, `11_08_26_speed_loop_bode_plot.png` | session_11_08, README | Replaced 06-10 (PM 72.1° / GM 10.4 dB at 1.23e4 rad/s; PM 71.7° / GM 10.1 dB at 1.27e3 rad/s). README still to update | ✅ Done |
| `11_08_26_*_Nyquist_plot.png` (3), new `11_08_26_*_pole_zero.png` (3) | session_11_08 | Replaced 06-10; Nichols charts dropped and deleted | ✅ Done |
| `11_08_26_bode_plot_step1…step5.png` | session_11_08 | Replaced 06-10 (Input Perturbation + Open-loop Output method); steps 6–7.2 and `_old` files deleted | ✅ Done |
| `11_08_26_d_axis_control_loop.png`, `11_08_26_q_axis_control_loop.png` | session_11_08 | Re-captured 06-10 | ✅ Done |
| `11_08_26_speed_control_loop.png` | session_11_08 | Re-captured 06-10 with the closed speed loop | ✅ Done |
| `21_08_26_*` (sampling, EKF noise) | session_21-08 | Optional re-run; sampling behaviour unchanged, current values change | ⏸ Deferred |
| `10_08_26_EKF_*` | session_10-08 | Re-run only if the EKF stays in the portfolio; its process model also uses λm = 0.00611 | ⏸ Deferred |
| `18_04_26_*`, `19_04_26_*`, `23_04_26_*`, `25_04_26_*` | April sessions | Keep as history (April firmware used Vdc = 48 V, λ = 0.00614); do not reuse as current results | — Keep |

---

## 3. Final reference values (use these everywhere)

| Quantity | Value | Note |
|---|---|---|
| R | **2.8 Ω** (model) | Per phase = datasheet 5.6 Ω line-to-line ÷ 2; measured 5.7–5.8 Ω line-to-line (2.85–2.9 Ω). Amplitude-invariant Park keeps per-phase R and L; **no 8.4 Ω / 3 mH** |
| L | 2 mH | **Assumed** — not on the datasheet; measure |
| Base rate | 1e-6 s | Confirmed 06-10-2026; set in simulation_basic.slx (sim.t_step in Motor_Parameters.m is documentation only) |
| Kv | 141.4 rpm/V | 2262 rpm / 16 V (datasheet no-load range 2149–2375 rpm) |
| λf | 3.55 mWb | Ke / (√3 · pp) |
| Kt | 0.0586 Nm/A | 1.5 · pp · λf; datasheet 600–1000 g·cm at 1 A ≈ 0.059–0.098 Nm/A |
| J / B | 3.8e-6 kg·m² / 4.5e-5 N·m·s/rad | Estimates (see section 4) |
| Current PI | Kp = 25.13, Ki = 35 186 | L·ωbw, R·ωbw, ωbw = 2π·2000 (R = 2.8 Ω) |
| Speed PI | Kp = 0.004775, Ki = 0.05655 | J·ωbw, B·ωbw, ωbw = 2π·200 (output = torque, N·m) |
| Vdc | 36 V | Needed: \|V\| = 13.1 V at 2262 rpm, 1 A (R = 2.8 Ω) → 30 V with 15% margin; 36 V kept for headroom |
| Voltage limit | ±18 V per axis | Ideally √(vd² + vq²) ≤ 18 V |
| Current / torque limit | iq_ref ±1 A; torque ±0.0586 Nm | Motor rating; Kt × 1 A (datasheet 600 g·cm at 1 A) |
| Peak test load | 0.05 Nm | ~15% below Kt × 1 A |
| Current loops | PM 72.1°, GM 10.4 dB, crossover 1.23e4 rad/s (1.96 kHz), delay margin 2.04 samples | Input Perturbation + Open-loop Output, Ts = 5e-5 (06-10) |
| Speed loop | PM 71.7°, GM 10.1 dB, crossover 1.27e3 rad/s (202 Hz), delay margin 1.97 samples | Input Perturbation + Open-loop Output, Ts = 5e-4 (06-10) |
| Theory | PM = 90° − θc/2 = 71.7°, GM = 20·log10(2/(ωbw·Ts)) = 10.1 dB | Both loops at fbw = fs/10 |
| Results | ~1 RPM settled error at 0.05 Nm; ~15 RPM lag during load ramp; ~54 RPM overshoot on the 0.03 Nm load drop; ~0.3 s recovery; iq ≈ 0.95 A | SIL run 06-10 (controller-side √3 and limits applied) |
| PIL link | MATLAB → XMC: `rpm_ramp, id_motor, iq_motor, theta_mech` (16 B); XMC → MATLAB: `Va, Vb, Vc, dummy` (16 B), 115200 baud, blocking | ω is computed inside the controller by differentiating θ |

---

## 4. Corrections per living document

### README.md (and `readmelk.md`, an exact copy — delete one)

**Status:** ✅ Done 06-10-2026 (README rewritten). ✅ `readmelk.md` deleted 06-10-2026.

| Line | Current | Correct to |
|---|---|---|
| 8 | "high-speed gimbal motor"; "hardware validation… actual motor control on silicon" | "gimbal motor"; "verified in MIL, SIL and PIL; the controller runs on the XMC4700 in PIL against a simulated motor" |
| 17, 46, 74 | PM 77.7° / 95.2° | PM 72° (current, GM 10.7 dB at 1.9 kHz), 72.2° (speed, GM 10.1 dB at 204 Hz) |
| 20–21, 44, 75, 83 | EKF "observability proven", "noise rejection validated", "no phase lag", "EKF estimates stable" in MIL | Move to a "Parallel study" line: "EKF built and tested in SIL alongside the loop; not used for control" |
| 24 | "Derived J & B from iFligh datasheet; validated against motor specs" | "Estimated J and B from datasheet data (iFlight); not measured" |
| 26, 45, 61 | "UART handshake @ 20 kHz"; "50 µs cycle deterministic"; UART "5e-5 s (20 kHz)" | "one exchange per 50 µs **simulation** step; each exchange takes ~2.8 ms wall-clock (32 B at 115200 baud)" |
| 30, 73 | "Real encoder feedback ✅ … rotor angle feedback working"; "Encoder integration ✅ Complete" | "Encoder capture (CCU4) brought up in April firmware; not used by the FOC loop (θ comes from the motor model)" |
| 31, 42 | "PWM dead time validated — 97.2 ns (< 100 ns spec)" | Remove from the model. 97.2 ns = XMC CCU8 setting (14 counts × 6.94 ns), configured but not measured. The Simulink dead time is a rising-edge delay rebuilt with an SR flip-flop |
| 32, 47, 77 | "Motor tested under load"; "✅ Controlled… tested stable"; "Closed-loop speed control… PIL validation on hardware" | Remove. Closed-loop speed control verified in MIL/SIL/PIL against a simulated motor |
| 42 | "59V supply" | 36 V |
| 47 | "0.06–0.1 Nm load torque" | "datasheet: 600–1000 g·cm at 1 A; simulation uses 0.05 Nm peak" |
| 53 | "FOC controller runs on real XMC4700 hardware (20 kHz)" | "…runs on the XMC4700 in PIL, one step per simulated 50 µs (not real time)" |
| 61 | "MATLAB → XMC: id, iq, θ, ω" | `rpm_ramp, id_motor, iq_motor, theta_mech` |
| 83, 88 | "<1 RPM error (perfect tracking)" | "~1 RPM settled error at 0.05 Nm; ≤27 RPM lag while the load ramps" |
| 89 | iq ±0.22 A, id ±0.02 A | Re-measure after re-simulation (MIL now shows iq ±0.03 A) |
| 91 | "Control Latency ~347 µs; acceptable within 50 µs cycle time" | Delete (self-contradictory; PIL is not real-time) |
| 104 | link `motor_parameters_derivation.md` | `Motor_parameters_derivation.md` (case breaks the link on GitHub) |
| 110 | "session_19-04-2026 — Latest hardware validation results" | "April firmware: FOC + motor **model** on the XMC (no real motor)" |
| 122 | `simulation_basic.slx` "SIL model" | Name the actual MIL / SIL / PIL model files |

### PROJECT_STATUS.md

**Status:** ✅ Done 06-10-2026.

| Line | Current | Correct to |
|---|---|---|
| 5 | "HARDWARE-SIMULATION FIDELITY ACHIEVED" | Remove (no hardware comparison exists) |
| 11 | "triple-loop cascaded FOC" | "cascaded speed loop + two current loops" |
| 16, 292 | "Gimbal-class high-Kv" | Low-Kv (141 rpm/V is low for hobby motors) |
| 18 | Flux 0.00611 Wb | 0.00355 Wb |
| 19–20 | "d-q equivalent 8.4 Ω / 3 mH (2/3 transform)" | Delete. Amplitude-invariant Park keeps R = 5.6 Ω, L = 2 mH |
| 22, 293 | "2262 RPM @ 1A"; "Rated… 2262 RPM @ MTPA" | 2262 rpm is the **no-load speed at 16 V**; operating point chosen for sizing |
| 27–31 | Voltage budget 24.33 / −7.82 / 25.54 V → 59 V, Vmax 29.5 V | vq = 14.8 V, vd = −5.2 V, \|V\| = 15.7 V → 36 V, Vmax 18 V |
| 37, 270–271 | Current Kp 37.7, Ki 105 558 / 105 595 | Kp 25.13, Ki 70 372 (also: two different Ki values in one file) |
| 38 | "Tdead ≤ 100 ns (real hardware)" | Model: rising-edge delay + SR flip-flop; XMC CCU8 configured to 97.2 ns (not measured) |
| 40 | "Voltage circle enforcement" | "Per-axis ±18 V limits (magnitude limit planned)" |
| 46–81 | "Three Major Debugging Victories", "For a Technical Hiring Manager" | Optional: move to a separate notes file; keep the status file factual |
| 98 | "Embedded HIL firmware + Encoder… real encoder feedback" | "Embedded FOC + motor model in C on XMC (20 kHz ISR); encoder capture tested separately" |
| 99 | "Motor Control Hardware Validation" | "Firmware motor-model validation on XMC" |
| 101 / 105 | session_11_08 listed twice; "GM ~70 dB (current), >6 dB (speed)"; "100× cascade frequency separation" | One row: PM 72°/72.2°, GM 10.7/10.1 dB; 10× separation |
| 106, 185, 203 | "hardware-simulation fidelity achieved / MATLAB simulation now matches real embedded FOC" | "carrier-peak sampling modelled as the XMC will do it" |
| 137–145, 165, 307–308 | 59 V, 44.3 V, "33% headroom", Vmax 29.5 V | 36 V, 15% margin, Vmax 18 V |
| 152–155 | "2/3 amplitude-invariant… requires R_dq = 8.4 Ω" | Delete; it is wrong |
| 177–181 | "Hardware validation", "open-loop FOC on hardware", "Closed-loop FOC… on hardware" | "…with the motor model running on the XMC" |
| 274 | Voltage circle ≤ 29.5 V | ≤ 18 V |
| 283 | Link `RIPPLE_MITIGATION_01-04-2026.md` | File does not exist; remove |
| 296–308 | "LOCKED" list (59 V, Vmax 29.5 V, L_dq) | Update to section 3 values |

### Motor_parameters_derivation.md

**Status:** ✅ Done 06-10-2026 (J/B kept, uncertainty note added; datasheet mass/height noted).

| Line | Current | Correct to |
|---|---|---|
| 4 | "iFligh" | iFlight |
| 13–14 | Length 25.8 mm, mass 72 g | Datasheet: height 17.8 mm, mass 64 g |
| 20 | "Rotor OD ≈ 36 mm (fits inside 40 mm stator)" | GM3506 is an **outrunner**: the rotor bell with magnets is the outside (Ø40 mm). A thin-ring estimate (J ≈ m·r²) gives ~6–7e-6 kg·m², up to ~1.8× the current 3.8e-6. Label J as an estimate; measure later (spin-down test) |
| 25 | Rotor mass 0.30 × 72 g = 21.6 g | 0.30 × 64 g = 19.2 g (if the 30% assumption is kept) |
| 66–72 | P_in = 16 V × 0.17 A treated as motor input | 0.17 A is supply current; P_mech also lumps iron losses and driver losses into B. Call B an "equivalent viscous loss" |
| 128–134 | "Expected: 7 second settling" | Delete. With 200 Hz bandwidth the reference response settles in ms; load recovery is set by J/B ≈ 85 ms (observed ~0.35 s) |

### MATHEMATICAL_FOUNDATION.md

**Status:** ✅ Done 06-10-2026. ⏸ EKF Q/R values to reconcile when the EKF is re-run.

| Line | Current | Correct to |
|---|---|---|
| 41 | L "Datasheet" | "Assumed (not on datasheet)" |
| 43 | λm = 0.00611 = 1/(Kv·2π/60·pp) | 0.00355 = 60/(2π·√3·pp·Kv) |
| 45 | Kt = 0.0867 | 0.0586 (0.0867 did not even match the old λ) |
| 85, 89 | Speed gains in "A/(rad/s)" | Speed PI outputs torque: N·m·s/rad and N·m/rad |
| 96–97 | "settles in ~5 cycles at 20 kHz = 2.5 ms"; "speed at 2000 Hz" | 2 kHz first-order loop: τ = 80 µs, ~0.3 ms settling; speed loop runs at 2 kHz |
| 104–229 | EKF section ("feed directly into the FOC current controllers", rank test "spans R⁴", Q = 800 vs 500 in session_10-08, R = 1e-4 vs 1e-3) | Label "Parallel study, not in the loop"; remove line 201's claim; make Q/R match the session; state the rank test was not computed |
| 238 | "Motor ramp (0→1700 RPM)" | EKF study only; current test ramps to ~212 rpm |

### CONTROL_DESIGN_DECISIONS.md

**Status:** ✅ Done 06-10-2026.

| Line | Current | Correct to |
|---|---|---|
| 9 | "three nested loops: Speed → Torque → Current" | Two cascaded levels: speed → (torque ÷ Kt) → d/q current loops |
| 21 | L = 3 mH, R = 8.4 Ω | L = 2 mH, R = 5.6 Ω (τ = 0.36 ms unchanged) |
| 40 | "settles in ~5 cycles at 2000 Hz = 2.5 ms" | τ = 80 µs |
| 50, 85–86 | Kp 37.7, Ki 105 595 | 25.13, 70 372 |
| 103 | "<100 ms settling with no overshoot — proof that pole-zero cancellation is optimal" | Settled ~1 RPM; ~100 RPM overshoot and ~0.35 s recovery on a 0.03 Nm load drop (slow J/B pole is cancelled, so disturbance rejection is slow) |
| 111–135 | EKF "eliminates sensor dependency"; "shunt resistors are already present"; "If encoder fails, EKF remains valid" | Parallel study; no current sensors yet; fault tolerance not tested |
| 150 | "XMC4700: No dedicated PWM block; manual generation" | Wrong: XMC4700 has CCU8 (used in session_15-04, with dead-time generator) |
| 153–156 | 44.3 V / 59 V / "$3 more" | 36 V sine-triangle (≈31 V with SVPWM + 15%) |
| 159–162 | Cycle counts ~200 / ~500 | Label "estimates, not measured" |
| 176–181 | Back-EMF 0.00611 × ω (mechanical) = 0.064 V at 100 rpm | Electrical speed: 0.00355 × (11 × 10.5) = 0.41 V at 100 rpm; "0.1 Ω shunt" is hypothetical |

### IMPLEMENTATION_ARCHITECTURE.md

**Status:** ✅ Done 06-10-2026 (scope note added; April firmware values flagged, not rewritten).

Describes the **April hand-written firmware** (`XMC4700/foc_controller.c`), not the Embedded Coder `Controllers.c` used in PIL. Say so at the top, or rewrite around `Controllers.c` + `PIL_IN_XMC/main.c`.

| Line | Current | Correct to |
|---|---|---|
| 14–16 | `foc_controller.c` → "Hardware PWM @ 20 kHz (actual motor control)" | Generated `Controllers.c` → PIL over UART; no motor control yet |
| 29, 43–47, 54–61 | λ 0.00611, R_DQ 8.4, L_DQ 0.003, KP 37.7, KI 105 558, **KP_SPEED 0.4763** | Section 3 values. KP_SPEED is **100× too large** (correct 0.004775) — also fix in `XMC4700/foc_controller.c` lines 20–41 |
| 96 | `clarke_transform(i_a, i_b, 0.0f)` | Pass i_c = −(i_a + i_b); with 0 the α/β values are wrong |
| 140–143, 231 | Simulink PI Kp 37.7, Ki 105 558, limits ±29.5 V (59 V) | 25.13 / 70 372, ±18 V (36 V) |
| 188–191 | "Alpitronic Connection" | Remove (interview note in a technical doc) |
| 197–204, 519 | "Voltage circle" / "Ellipse constraint" in Simulink | Simulink uses per-axis saturation |
| 323, 386 | ISR "via CCU4 interrupt"; "PWM Registers (CCU40)" | PWM is CCU8 |
| 335 | "Total ISR latency < 20 µs" | Not measured; label estimate |
| 349 | iq_ref clamp (0, I_RATED) | Allows no braking current; use ±I_RATED |
| 355–356 | Speed gain units A/(rad/s) | N·m·s/rad (torque output) |
| 419 | "SIL model matches firmware within 1%" | Not shown anywhere; remove |
| 424 | "0→1700 RPM" | April test; label |

### session_11_08_2026.md (stability)

**Status:** ✅ Done 06-10-2026 (rewritten: new method, new images, pole-zero maps; Nichols removed). The list below is the original finding.

- Title says "Session 10-08-2026"; file is 11-08.
- Line 26: "Vdc/√3 = 29.5 V" is wrong twice (59/√3 = 34 V; the limit was 59/2; now 18 V).
- Lines 36–90: all margins, bandwidths and the "100× separation" come from the flawed setup. Replace with section 3 values.
- Line 43: "moved poles from right-half plane (unstable) → left-half plane" — remove; the plant was never unstable.
- Lines 106–138 (method: Input Perturbation + Open-loop Output on `iq_motor`) → Loop Transfer at `vq_ref` / `vd_ref` / `T_net`, `linearizeOptions('SampleTime', …)`, `margin(-L)`.
- Line 184: "Ready for submission" → remove.

### session_24-08-2026.md (SIL/PIL)

**Status:** ✅ Done — updated 06-10-2026 (gains, dead-time wording, SIL observations, PIL timing and comparison). ✅ Base rate corrected to 1e-6 s (06-10-2026).

| Line | Current | Correct to |
|---|---|---|
| 15, 49 | Base rate 5e-7 s | Confirm one value: README says 1e-6, `Motor_Parameters.m` says `sim.t_step = 5e-6`, sessions 21/24 say 5e-7 |
| 54 | PI Kp 37.7, Ki 105 558 | 25.13, 70 372 (what the generated code actually contains) |
| 67 | "Dead time insertion (97.2 ns)" | Rising-edge delay + SR flip-flop (value = the Simulink delay setting) |
| 86 | "mechanical time constant ~50 ms; faster control is unstable" | J/B ≈ 85 ms; remove "unstable" |
| 219 | "SIL runs @ 20 kHz → saves 80 kB/s" | 115200 baud ≈ 11.5 kB/s max; remove |
| 350 | "Total roundtrip latency ~50 µs" | ~2.8 ms wall-clock per step (32 B at 115200 baud) |
| 370–375 | PIL differences explained by "real PWM duty steps (~1.5 V)" and "real ADC quantization" | In PIL there is no PWM or ADC on the XMC; differences come from float32 packing (θ, currents) and the double→float conversion. Re-explain after re-run |
| 419 | "Model ready for PIL real-time testing" | PIL is not real time |

### session_21-08-2026.md (sampling + EKF noise)

**Status:** ⏸ Deferred until the EKF is re-run.

- Line 9, 107–111, 190: "simulation now accurately/exactly mirrors real-world hardware" / "Perfect Match" → "carrier-peak sampling now modelled as on the XMC"; no hardware data compared.
- Line 46: "EKF suitable for production deployment… cleaned before use in PI controllers" → EKF not in the loop.
- Line 42: "No artificial phase lag" → not measured.
- Lines 79–83: peak detection works only because 25 µs is an exact multiple of the 5e-7 s step; a counter-based trigger is safer.
- Line 171: "~3 to 8 µs" ISR time and "Space Vector" → estimate; modulation is sine-triangle.

### session_10-08-2026.md (EKF)

**Status:** ⏸ Deferred until the EKF is re-run.

- Lines 13–19, 89–91, 145, 165–169: "proves observability", "production-ready (no need for encoder)", "Proof: estimates bounded when encoder disconnected" → "converges in SIL with ideal measurements; observability argued, not formally tested; not in the control loop".
- Lines 53–54: Q/R differ from `MATHEMATICAL_FOUNDATION.md`; pick one.
- EKF process model uses λm = 0.00611; update to 0.00355 if re-run.

### TEST_VALIDATION_PLAN.md (April plan)

**Status:** ✅ Done 06-10-2026 (status banner added; numbers inside left as April plan).

- Lines 29, 156, 297, 339, 382–412, 425: 51 V / 59 V scenarios and cost arguments → 36 V.
- Lines 511–516: vq = 2605.9 × 0.00611 = 15.9 V and "8.4 Ω" → 2605 × 0.00355 = 9.2 V, R = 5.6 Ω.
- Line 886: "speed ceiling @ 51 V ≈ 2262 RPM" → recompute.
- Mark the plan "April 2026, pre-correction" or update the numbers.

### XMC4700/FOC_INTEGRATION_GUIDE.md

**Status:** ✅ Done 06-10-2026 (marked as plan/template).

- Uses SVPWM, `Vdc = 48 V`, `pole_pairs = 3` (lines 21, 187) — a generic template, not this motor. Label as template or update to sine-triangle / 36 V / pp = 11.
- Describes four generated modules (motor, current, speed, inverter) running on the XMC; the actual generated code is one `Controllers` module. Mark as plan.

### Firmware constants (April projects)

**Status:** ⬜ Open — code files, left unchanged (historical firmware); flagged in IMPLEMENTATION_ARCHITECTURE.md.

| File | Line | Current | Note |
|---|---|---|---|
| `XMC4700/foc_controller.c` | 20–41 | R 8.4, L 0.003, λ 0.00611, Kp/Ki 37.7/105 558, **KP_SPEED 0.4763** | Update or mark obsolete |
| `XMC4700/17_04_2026/…/main.c`, `25_04_2026/…/main.c`, `20_04_2026/…/main.c` | 30–47 | `VDC_NOMINAL 48.0f`, `MAX_FLUX 0.00614f` | Third bus voltage in the project; old flux |
| `XMC4700/17_04_2026/…/foc_algorithm_xmc.c`, `25_04_2026/…` | 14–15 | R 8.4, L 0.003 | Per-phase values apply |
| `XMC4700/main_foc.c` | 52 | Vdc 48 V, pole pairs 3, 16 kHz | Generic template |

---

## 5. Claims to remove or reword

*Status: ✅ Done 06-10 in the living docs (README, PROJECT_STATUS, MATHEMATICAL_FOUNDATION, CONTROL_DESIGN_DECISIONS, IMPLEMENTATION_ARCHITECTURE, session_24-08); a last search found no remaining claims there. Historical logs (session_19-04 etc.) carry the banner instead. ⬜ Deferred: EKF claims in `session_10-08` and `session_21-08` until the EKF re-run. Planning, checklist and config docs (TEST_VALIDATION_PLAN, TROUBLESHOOTING, PWM_CONFIGURATION_DAVE's configured 97.2 ns) left as they are: they state targets or settings, not results.*

| Claim | Where | Reality |
|---|---|---|
| "Motor tested under load", "controlled and validated", "tested stable" | README 32, 47; readmelk | The real GM3506 has not been driven by this controller (it was spun with the Arduino SimpleFOC library) |
| "Motor control proven working on XMC4700 hardware", "Motor Behavior ✅ Validated on hardware" | session_19-04 lines 1, 441, 445 | A motor **model** ran in the XMC firmware |
| "open-loop / closed-loop FOC on hardware" | PROJECT_STATUS 177–181 | Same: motor model on the MCU |
| "Real encoder feedback ✅ working"; "Encoder integration complete" | README 30, 73; PROJECT_STATUS 98, 176, 207 | CCU4 capture brought up separately ("Awaiting HW test", PROJECT_STATUS 93); not in the FOC loop |
| "PWM dead time validated, 97.2 ns (< 100 ns spec)" | README 31, 42; PROJECT_STATUS 38, 96; session_24-08 67 | XMC CCU8 configured to 14 counts; the PulseView capture shows one output only, so dead time was not measured. "< 100 ns spec" reads backwards (dead time must exceed the switch turn-off time). If the TLE9879 shield is the power stage, its own driver sets dead time |
| "20 kHz ISR" for the controller | README, IMPLEMENTATION_ARCHITECTURE | True only for the April hand-written firmware with the motor model. The generated `Controllers.c` has not run from an ISR |
| "UART @ 20 kHz, 50 µs deterministic", "~50 µs roundtrip", "~347 µs latency" | README 26, 45, 91; session_24-08 350 | PIL runs one exchange per simulated 50 µs; ~2.8 ms per exchange in real time |
| "Hardware-simulation fidelity achieved", "exactly mirrors real-world FOC", "Perfect Match" | PROJECT_STATUS 5, 106, 185, 203; session_21-08 | No hardware measurement compared |
| "EKF: observability proven", "no encoder dependency", "production-ready", "fault-tolerant fallback" | README, MATHEMATICAL_FOUNDATION, CONTROL_DESIGN_DECISIONS, session_10-08, session_21-08 | SIL study with ideal plant; not in the loop; no formal rank test |
| "Current sensors (shunt resistors) are already present" | CONTROL_DESIGN_DECISIONS 117 | Current sensing is "upcoming" (README 78) |
| "Physics-based J & B… validated against motor specs" | README 24 | Estimates; not measured; rotor geometry assumed wrong (outrunner) |
| "<1 RPM error, perfect tracking"; "<100 ms settling, no overshoot" | README 83, 88; CONTROL_DESIGN_DECISIONS 103 | ~1 RPM settled; ~15 RPM during load ramp; ~54 RPM overshoot on load drop (SIL 06-10) |
| "PIL noise from real ADC / real PWM quantization" | session_24-08 370–375 | No ADC/PWM involved in PIL |
| "SIL matches firmware within 1%" | IMPLEMENTATION_ARCHITECTURE 419 | Never shown |
| "high-speed gimbal motor", "high-Kv" | README 8; PROJECT_STATUS 16, 292 | Gimbal motors are low-speed, low-Kv |

---

## 6. Historical session logs

*Status: ✅ Done 06-10. Banner added to 19 logs + the constants `.txt` (current values: R 2.8 Ω per phase, margins 72° / 10.1–10.4 dB, PIL-only scope). `session_19-04` has the 0.00614 → 0.00355 note under Bug #2. Not bannered: `11_08` and `24-08` (rewritten, current); `10-08` and `21-08` (deferred until the EKF re-run).*

Leave the text (it is the development log), but add one banner line at the top of each so old numbers are not read as current:

> *Historical log. Values superseded on 05-10-2026 (λf 3.55 mWb, Vdc 36 V, R 5.6 Ω / L 2 mH per phase, margins 72°). See `CORRECTIONS_05-10-2026.md`.*

Files: `session_31-03`, `01-04`, `02-04`, `09-04`, `10-04`, `15-04`, `16-04`, `17-04`, `18-04`, `19-04`, `24-04`, `25-04`, `07-05`, `10-08`, `11_08`, `21-08`, `24-08`, and the `XMC4700/*/session_*.md`, `IMPLEMENTATION_COMPLETE.md`, `DAVE_INTEGRATION_GUIDE.md`, `VERIFICATION_CODE_CONSTANTS_18_04_2026.txt`. They contain 59 V / 51 V / 48 V, 8.4 Ω / 3 mH, λ = 0.00611–0.00614 and "hardware validated" wording.

`session_19-04-2026.md` lines 143–200 explain a flux bug (0.1628 → 0.00614). Add a note that 0.00614 itself was later corrected to 0.00355 (√3).

---

## 7. Checks still open

1. **Measure L** — **Status: ⬜ Open.** (LCR meter, line-to-line ÷ 2). L sets the current gains and the decoupling.
2. **Measure Kt / λf directly:** — **Status: ⬜ Open.** spin the motor by hand or drill, scope one line-to-line voltage, λf = V_LL,peak / (√3 · ωe). This settles the 0.059–0.098 Nm/A datasheet range.
3. **Measure J** — **Status: ⬜ Open.** (spin-down or step test) — the outrunner geometry suggests J may be ~1.8× the estimate.
4. **Confirm the Simulink fixed step** — **Status: ✅ Done 06-10-2026:** 1e-6 s confirmed (set in simulation_basic.slx); README, session_24-08 and Motor_Parameters.m (sim.t_step, documentation only) aligned.
5. **Check θ wrap-around:** — **Status: ✅ Done (handled in the model).** the controller differentiates `theta_mech` to get speed. If the plant wraps θ at 2π, each wrap creates a speed spike. Unwrap θ or wrap the difference.
6. **Speed-loop integrator** — **Status: ✅ Done 06-10-2026** (the PI integrator limits were [0, 0.1] with initial condition 0, pinning the integrator at its limit; made symmetric). Speed loop now shows the integrator and PM 71.7° / GM 10.1 dB.
7. **Dead time:** — **Status: ⬜ Open.** read the Simulink delay value and use that number; check it against the gate driver of the power stage you will use.
8. **Power stage:** — **Status: ⬜ Open.** if the TLE9879 shield is used, it runs its own FOC over SPI, and the XMC CCU8 PWM / dead-time path does not apply.
9. **Phase resistance may be line-to-line.** — **Status: ✅ Done 06-10-2026** (confirmed; model now R = 2.8 Ω). `Aurdino/bldc_shield_single_motor_test_bemf.ino` sets `FOC_R_PHASE = 2.7 Ω`, about half the datasheet 5.6 Ω. Gimbal datasheets often quote resistance between two wires; if so, the per-phase R is 2.8 Ω and the model's 5.6 Ω is 2× too high (affects Ki = R·ωbw, copper loss, the voltage budget and the B estimate). Measure between two motor leads and halve.
10. **Hardware bring-up wording.** — **Status: ✅ Done 06-10-2026** (README, deck and talking points already use the BEMF/Infineon-library wording; sketch comment corrected). The GM3506 was spun from an Arduino Uno with Infineon's `TLE9879_Group` library in `setMode(BEMF)` (sensorless back-EMF commutation running inside the TLE9879's own Cortex-M3). The first sketch's comment says "Field Oriented Control (FOC)" but the code selects BEMF. Describe it as "motor and power stage brought up with Infineon's library", not as FOC or as this project's controller.
11. **Power stage for the real-time step.** — **Status: ⬜ Open.** The TLE9879 shield takes SPI commands, not external PWM, so "run `Controllers.c` from the XMC PWM ISR" needs either a PWM-driven half-bridge shield (e.g. Infineon IFX007T BLDC shield) or porting the controller to the TLE9879's Cortex-M3. The XMC CCU8 / 97.2 ns dead-time path applies only to a PWM-driven stage.
12. **Resistance measured 05-10-2026** — **Status: ✅ Done:** 5.7–5.8 Ω between two terminals → confirms the datasheet 5.6 Ω is line-to-line. Model uses **R = 2.8 Ω** per phase (datasheet ÷ 2; Ki = 35 186). Voltage needed 13.1 V (≈30 V bus with 15% margin; 36 V gives ~38% headroom). Measure L the same way (line-to-line ÷ 2).
13. **Extra q-axis pole near z ≈ 0.40** — **Status: ✅ Closed 06-10-2026:** no such pole. It was a misreading of the plot; the q-axis map matches the d-axis (zero 0.930, poles 0.932 and 1). Removed from session_11_08 and the Parameters & Stability doc.
14. **Voltage limit on the magnitude** — **Status: ⬜ Open.** The ±18 V limits are per axis; strictly √(vd² + vq²) ≤ Vdc/2. Same result at the 13.1 V sizing point.
15. **First-sample speed glitch** — **Status: ⬜ Open.** The Discrete Derivative for θ inside the triggered Current/Speed subsystems divides by elapsed time, which is 0 on the first call (`Controllers.c` ~line 150 and 403), causing a −15 RPM dip at t = 0 in SIL and PIL. Fix: Unit Delay + difference + gain 1/Ts, or make the subsystems periodic.
