# Motor Parameters Derivation — J and B Calculation

**Date:** 09-04-2026  
**Motor:** iFlight (iPower) GM3506 PMSM (11 pole pairs)  
**Source:** Datasheet specifications + physics-based calculation

---

## Rotor Inertia (J) Calculation

### Given Specifications
- Motor outer diameter: 40 mm
- Motor length: 25.8 mm *(datasheet: height 17.8 mm incl. encoder housing)*
- Total motor mass: 72 g *(datasheet: 64 ± 0.2 g)*
- Configuration: 24N/22P (11 pole pairs)

### Rotor Geometry Estimation

**Assumptions:**
- Rotor OD ≈ 36 mm (fits inside 40 mm stator)
- Rotor hub ID ≈ 10 mm (typical shaft interface)
- Rotor mass ≈ 30% of total motor mass (rest: stator, windings, housing)

**Calculated rotor mass:**
$$m_{rotor} = 0.30 × 72 \text{ g} = 21.6 \text{ g} = 0.0216 \text{ kg}$$

### Hollow Cylinder Inertia Formula

The rotor acts as a hollow cylinder rotating about its central axis:

$$J = \frac{1}{2} m (r_o^2 + r_i^2)$$

Where:
- $r_o = 18$ mm = 0.018 m (outer radius)
- $r_i = 5$ mm = 0.005 m (inner hub radius)
- $m = 0.0216$ kg (rotor mass)

### Calculation

$$J = \frac{1}{2} × 0.0216 × (0.018^2 + 0.005^2)$$

$$J = \frac{1}{2} × 0.0216 × (0.000324 + 0.000025)$$

$$J = \frac{1}{2} × 0.0216 × 0.000349$$

$$J = 3.77 \times 10^{-6} \text{ kg·m}^2 ≈ \boxed{3.8 \times 10^{-6} \text{ kg·m}^2}$$

> **Note (06-10-2026):** this is an estimate with two weak assumptions. (1) With the datasheet mass of 64 g, the same 30% rule gives 19.2 g and J ≈ 3.35e-6 kg·m². (2) The GM3506 is an **outrunner**: the rotor is the outer bell (Ø40 mm) carrying the magnets, so most rotor mass sits near r ≈ 19 mm; a thin-ring estimate (J ≈ m·r²) gives up to ≈ 7e-6 kg·m². J is therefore uncertain in the range ~3–7e-6 kg·m²; the model keeps 3.8e-6 until it is measured (spin-down or step test).

---

## Viscous Damping Coefficient (B) Calculation

### Power Analysis at No-Load

**Operating Conditions:**
- Supply voltage: 16 V
- No-load current: 0.17 A
- No-load RPM: 2149–2375 RPM (average ≈ 2262 RPM)
- Phase resistance: 5.6 Ω

**Angular velocity:**
$$\omega = 2262 \text{ RPM} × \frac{2π}{60} = 236.8 \text{ rad/s}$$

### Power Budget

**Input power:**
$$P_{in} = V × I = 16 × 0.17 = 2.72 \text{ W}$$

**Copper loss (I²R heating):**
$$P_{Cu} = I^2 × R = 0.17^2 × 5.6 = 0.162 \text{ W}$$

**Mechanical loss (friction + damping):**
$$P_{mech} = P_{in} - P_{Cu} = 2.72 - 0.162 = \boxed{2.558 \text{ W}}$$

### Damping Equation

At no-load, the mechanical power loss equals:
$$P_{mech} = B · \omega^2 + T_f · \omega$$

Where:
- $B$ = viscous damping coefficient (N·m·s/rad)
- $T_f$ = Coulomb friction torque (N·m)

**Friction estimation:**
For a gimbal motor with quality bearings, friction is minimal. Estimate friction torque as ~30% of total loss:

$$T_f · \omega = 0.30 × P_{mech} = 0.30 × 2.558 = 0.767 \text{ W}$$

$$T_f = \frac{0.767}{236.8} = 0.00324 \text{ N·m}$$

### Solving for B

$$P_{mech} = B · \omega^2 + T_f · \omega$$

$$2.558 = B × 236.8^2 + 0.00324 × 236.8$$

$$2.558 = B × 56073 + 0.767$$

$$B = \frac{2.558 - 0.767}{56073} = \frac{1.791}{56073}$$

$$B = 3.19 \times 10^{-5} \text{ N·m·s/rad}$$

**Conservative estimate** (if damping dominates over friction):
$$B ≈ \frac{2.558}{56073} = 4.56 \times 10^{-5} \text{ N·m·s/rad} ≈ \boxed{4.5 \times 10^{-5} \text{ N·m·s/rad}}$$

---

## Comparison: Calculated vs Legacy Values

| Parameter | Legacy (Session Start) | Calculated (Physics-Based) | Ratio | Error |
|-----------|---|---|---|---|
| **J** | 2.2 × 10⁻⁵ kg·m² | 3.8 × 10⁻⁶ kg·m² | 5.8× | Overestimated |
| **B** | 1.0 × 10⁻⁶ N·m·s/rad | 4.5 × 10⁻⁵ N·m·s/rad | 45× | Underestimated |

---

## Impact on Speed Controller Ki Gain

### Formula
$$K_i = B × 2π × f_{bw}$$

Where $f_{bw} = 200$ Hz (speed loop bandwidth)

$$\omega_{bw} = 2π × 200 = 1256.6 \text{ rad/s}$$

### Legacy Parameters
$$K_{i,legacy} = 1 × 10^{-6} × 1256.6 = 0.00126$$

**Observed:** Settling time 28 seconds  
**Workaround:** Used Ki×20 = 0.0252 → 7 second settling

### Calculated Parameters
$$K_{i,calc} = 4.5 × 10^{-5} × 1256.6 = 0.0565$$

**Note:** with the speed PI zero cancelling the mechanical pole, the reference response is set by the 200 Hz bandwidth (milliseconds); the load-disturbance recovery is set by J/B ≈ 85 ms (observed ~0.3 s in SIL). The earlier "7 second settling" figures came from the legacy parameters and do not apply.

---

## Conclusion

The J and B values are **estimated from public iFlight datasheet data** using standard physics equations (hollow-cylinder inertia, no-load power analysis). They are estimates, not measurements: J depends on the assumed rotor geometry, and B lumps friction, iron and driver losses into one equivalent viscous term. Both should be confirmed by measurement.

**Implementation:** Motor_Parameters.m contains both legacy and calculated values, allowing side-by-side comparison during validation testing.

**For Hardware:** Use calculated values (Ki ≈ 0.0565), which are physics-grounded and don't require empirical multipliers.

---

## References

- **Hollow Cylinder Inertia:** Goldstein, H. (1980). Classical Mechanics. 2nd ed. Addison-Wesley.
- **Power Analysis:** Motor no-load test at rated voltage (iFlight datasheet, 16 V specification; 0.17 A is the DC supply current)
- **Viscous Damping:** Estimated from mechanical power loss via $P = B·\omega^2$ dominance at high speed

---
