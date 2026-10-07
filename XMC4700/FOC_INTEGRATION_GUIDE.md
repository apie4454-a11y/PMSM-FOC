# XMC4700 FOC Control Integration Guide

> **Status note (06-10-2026):** plan/template, not implemented. It assumes four generated modules, SVPWM, Vdc = 48 V and pole_pairs = 3 (template values). The project instead generates one `Controllers` module (Embedded Coder), uses sine-triangle PWM, a 36 V bus and pp = 11, and has been verified up to PIL (see `session_24-08-2026.md`).


## Overview

This guide explains how to integrate the 4 MATLAB-generated code modules (Motor Model, Current Controller, Speed Controller, Inverter Model) into your XMC4700 firmware using DAVE IDE.

**System Architecture (CORRECTED 21-Aug-2026):**

```
Main Loop (Continuous, background):
  ├─ FOC_Motor_Simulation()         ← Motor_Model_step() at 0.5 µs resolution
  └─ Every 10 ISR cycles (2 kHz):
     └─ FOC_Speed_Controller_Update() ← Speed_controller_step(), sets Te_ref

ISR @ 20 kHz (Lean, real-time):
  ├─ Read motor state (id, iq, rpm_actual, omega_ele)
  ├─ FOC_ISR_Handler()
  │  ├─ current_controller_step()      (PI: Id/Iq → Vd/Vq)
  │  ├─ FOC_Vdq_to_SVPWM()             (space vector PWM)
  │  ├─ Phase_VSI_Maths_Model_step()   (inverter model: PWM → 3-phase voltages)
  │  └─ FOC_Update_PWM_Duty()          (update CCU8 shadow registers)
  └─ increment speed_controller_counter (for 2 kHz timing)
```

**Key Change:** Motor simulation moved to main loop (not ISR) for realistic dynamics at 0.5 µs resolution while keeping ISR lean and deterministic.

---

## Part 1: File Organization

### Directory Structure

```
XMC4700/15_04_2026/15_04_26_PWM_CCU8/
├── foc_integration.h          ← Core orchestration header
├── foc_integration.c          ← FOC implementation
├── main_foc.c                 ← Firmware template
│
├── Motor_Model.h/.c           ← MATLAB generated (motor dynamics)
├── current_controller.h/.c    ← MATLAB generated (current PI)
├── speed_controller.h/.c      ← MATLAB generated (speed PI)
├── Phase_VSI_Maths_Model.h/.c ← MATLAB generated (inverter model)
│
├── rtwtypes.h                 ← MATLAB runtime types
├── zero_crossing_types.h      ← Zero-crossing support (current_controller)
│
└── Documentation/
    └── FOC_INTEGRATION_GUIDE.md
```

### Copy Generated Code

**Your setup (flat folder structure):**
All files already in: `XMC4700/15_04_2026/15_04_26_PWM_CCU8/`
- No additional copying needed
- Just add these files to DAVE project:
  - foc_integration.c
  - Motor_Model.c, Motor_Model_data.c
  - current_controller.c
  - speed_controller.c
  - Phase_VSI_Maths_Model.c

---

## Part 2: DAVE IDE Configuration

### Step 1: Verify PWM CCU8 Apps (Already configured in your project)

**Important:** All 3 PWM slices run synchronized at same frequency!

**For each phase (A, B, C):**

| Parameter | Value |
|-----------|-------|
| CCU8 App | PWM_CCU8_0, PWM_CCU8_1, PWM_CCU8_2 |
| Period | 50 µs (20 kHz) |
| Output Pin | Connected to digital IOs (Pulse_A, Pulse_B, Pulse_C) |
| Destination | Gate driver inputs for inverter switches |
| Shadow Update | **MUST be enabled** |
| Mode | Center-aligned |

**Architecture:** CCU8 ch1 outputs → Digital IO pins → Inverter gate drivers (+ complementary switches)

### Step 2: Verify VADC Configuration (Already configured in your project)

**Check your VADC settings match:**

**ISR → PWM Duty Update Flow:**
```
VADC triggers ISR @ 20 kHz (PWM_CCU8_0 peak)
        ↓
   Motor_FOC_ISR()
   • current_controller_step() → Vd_ref, Vq_ref
   • SVPWM conversion → duty_a, duty_b, duty_c (0-32000)
   • FOC_Update_PWM_Duty() → Update CCU8 shadow registers
        ↓
   Shadow latches to actual CCU8 at next PWM period
        ↓
3× PWM outputs change (Pulse_A, Pulse_B, Pulse_C)
        ↓
 Inverter switches at new duty cycles
```

**VADC App Settings:**

| Parameter | Value |
|-----------|-------|
| App Name | ADC_MEASUREMENT_ADV_0 |
| Channel | 0 or 1 (dummy, not used) |
| Trigger Source | PWM_CCU8_0 (Phase A) period |
| ISR | Enable + Attach to Motor_FOC_ISR() |
| Priority | 2 (higher than other interrupts) |

**Key Point:** Single VADC trigger drives 20 kHz ISR, which updates all 3 PWM phases

### Step 3: Optional: UART for Debugging

| Parameter | Value |
|-----------|-------|
| App Name | UART_0 |
| Baud Rate | 115200 |
| Data Bits | 8 |
| Stop Bits | 1 |
| Flow Control | None |

---

## Part 3: Project Setup

### Step 1: Add Source Files to Project

In DAVE IDE Project Explorer, add these .c files to your project:

1. `foc_integration.c`
2. `Motor_Model.c`
3. `Motor_Model_data.c`
4. `current_controller.c`
5. `speed_controller.c`
6. `Phase_VSI_Maths_Model.c`

**All files are in the same folder:** `15_04_2026/15_04_26_PWM_CCU8/`

### Step 2: Add Include Paths

In DAVE IDE Project Properties → C/C++ Build → Settings → Compiler → Includes:

Add these paths (adjust if files are in project root):
```
${PROJ_DIR}
```
(All header files should be in same folder as source files or on existing path)

### Note on File Location
**You already have DAVE project at:** `15_04_2026/15_04_26_PWM_CCU8/`
- All generated model files are there
- foc_integration.h/c are there
- No separate "Generated_Code" subfolder needed

### Step 3: Compiler Flags

For **release build**, add optimization flags (if not already set):
- `-O2` (optimization level 2)
- `-ffast-math` (optional, for speed)
- `-march=armv7-m` (ARM Cortex-M4)

---

## Part 4: Integration Implementation

### Step 1: Update main.c

Replace your current `main.c` with `main_foc.c`, OR integrate the key parts:

```c
#include "foc_integration.h"

void Motor_FOC_ISR(void)
{
    DIGITAL_IO_ToggleOutput(&DIGITAL_IO_0);  /* Debug LED toggle */
    FOC_ISR_Handler();
}

int main(void)
{
    if (DAVE_Init() != DAVE_STATUS_SUCCESS) while(1);
    
    /* Initialize FOC (Vdc=48V, pole_pairs=3, isr_freq=20kHz) */
    FOC_Initialize(48.0f, 3, 20000);
    
    /* Start PWM */
    PWM_CCU8_Start(&PWM_CCU8_0);
    PWM_CCU8_Start(&PWM_CCU8_1);
    PWM_CCU8_Start(&PWM_CCU8_2);
    
    /* Start ADC (triggers ISR) */
    ADC_MEASUREMENT_ADV_StartADC(&ADC_MEASUREMENT_ADV_0);
    
    while(1)
    {
        FOC_Motor_Simulation();  /* Continuous motor at 0.5 µs resolution */
        
        if (FOC_Should_Run_Speed_Controller()) {
            FOC_Speed_Controller_Update(speed_command);  /* Every 10 ISR = 2 kHz */
        }
    }
}
```

### Step 2: Fix Global Variable Declarations (Already Done ✅)

**Status:** All global variable naming conflicts already resolved in your files:
- Motor_Model: `Motor_Model_rtU`, `Motor_Model_rtY`, `Motor_Model_rtDW`
- current_controller: `current_controller_rtU`, `current_controller_rtY`, `current_controller_rtDW`
- speed_controller: `speed_controller_rtU`, `speed_controller_rtY`, `speed_controller_rtDW`
- Phase_VSI_Maths_Model: `Phase_VSI_Maths_Model_rtU`, `Phase_VSI_Maths_Model_rtY`

All extern declarations are in `foc_integration.h` - no changes needed!

### Step 3: Implement PWM Update Function (CRITICAL)

This function updates CCU8 shadow registers to change inverter switching duty cycles.

```c
void FOC_Update_PWM_Duty(uint16_t duty_a, uint16_t duty_b, uint16_t duty_c)
{
    /* duty_a/b/c: 0-32000 (CCU8_MAX_DUTY) maps to 0-100% of PWM period */
    
    /* Update CCU8 shadow registers (takes effect at next PWM period) */
    /* These outputs go to Pulse_A, Pulse_B, Pulse_C digital IOs */
    
    /* Option 1: Using DAVE PWM_CCU8 API */
    uint8_t duty_percent_a = (uint8_t)((duty_a * 100) / 32000);
    uint8_t duty_percent_b = (uint8_t)((duty_b * 100) / 32000);
    uint8_t duty_percent_c = (uint8_t)((duty_c * 100) / 32000);
    
    PWM_CCU8_UpdateDutyCycle(&PWM_CCU8_0, duty_percent_a);
    PWM_CCU8_UpdateDutyCycle(&PWM_CCU8_1, duty_percent_b);
    PWM_CCU8_UpdateDutyCycle(&PWM_CCU8_2, duty_percent_c);
    
    /* Option 2: Direct register access (if DAVE API unavailable) */
    /* XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(CCU80_CC80, duty_a);
       XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(CCU81_CC81, duty_b);
       XMC_CCU8_SLICE_SetTimerCompareMatchChannel1(CCU82_CC82, duty_c); */
}
```

**Critical:** Must use shadow register update to avoid glitches. Check your DAVE PWM_CCU8.h for exact API.
```

---

## Part 5: Compilation & Testing

### Step 1: Compile

In DAVE IDE:
1. Right-click project → Build Project
2. Fix any errors (likely include path or naming conflicts)

**Common Errors:**

| Error | Solution |
|-------|----------|
| `undefined reference to Motor_Model_step` | Check if Motor_Model.c is in project |
| `rtU already declared` | Rename global structs to avoid conflicts |
| `include path not found` | Check C/C++ Build → Include Paths |

### Step 2: Load onto XMC4700

1. Connect XMC4700 via J-Link/OpenOCD
2. In DAVE IDE: Right-click → Debug As → Embedded C/C++ Application
3. Firmware should run and PWM outputs should appear on P3.0-3.2

### Step 3: Verify ISR Execution

**Debug Test:**
1. Attach debugger
2. Set breakpoint in `Motor_FOC_ISR()`
3. Observe breakpoint hit ~20,000 times per second
4. Verify LED toggling frequency matches PWM frequency (20 kHz)

**Telemetry Test:**
- Add UART output to main loop (print Id, Iq, Vd, Vq, RPM)
- Connect serial terminal at 115200 baud
- Command speed reference via UART: `S1500` → set 1500 RPM

---

## Part 6: Hardware Connection Diagram

**For simulation:** No external hardware needed. Voltages loop back through Phase_VSI_Maths_Model.

**Your Hardware Setup:**
```
XMC4700 CCU8 Outputs → Digital IOs → Gate Drivers
├─ PWM_CCU8_0 ch1 → Pulse_A (gate driver input)
├─ PWM_CCU8_1 ch1 → Pulse_B (gate driver input)
└─ PWM_CCU8_2 ch1 → Pulse_C (gate driver input)
         ↓
Complementary gate signals control 6 inverter switches (high + low side each phase)
```

**Current sensing (future):**
- VADC Ch.0 ← Phase A current
- VADC Ch.1 ← Phase B current
- Phase C calculated: I_c = -(I_a + I_b)

---

## Part 7: System Parameters to Customize

Edit `foc_integration.h` and update these based on your motor:

```c
#define DEFAULT_Vdc              48.0f    /* DC link voltage (V) */
#define DEFAULT_POLE_PAIRS       3        /* Pole pairs for your motor */
#define DEFAULT_ISR_FREQ         20000    /* ISR frequency (Hz) = 1/Ts */

/* In FOC_Initialize() call in main.c: */
FOC_Initialize(48.0f,   /* Your Vdc */
               3,       /* Your pole_pairs */
               20000);  /* Your ISR frequency */
```

---

## Part 8: Troubleshooting

| Issue | Diagnosis | Fix |
|-------|-----------|-----|
| PWM not switching | No ISR firing | Check VADC trigger configuration |
| ISR crashes | Memory corruption | Check stack size (increase to 2KB) |
| Motor not spinning | Wrong Vd/Vq | Verify SVPWM conversion math |
| Oscillating output | Tuning issue | Adjust PI gains in Simulink models |
| Phase noise | Discrete-time delay | Verify motor model timestep = ISR period |

---

## Part 9: Next Steps

1. **Validate Motor Model:** Monitor id, iq output matches Simulink
2. **Tune PI Controllers:** Adjust gains for stable speed control
3. **Test Speed Ramp:** Command 0 → 1500 RPM and observe response
4. **Add Real Sensors:** Replace simulated motor with actual motor + current sensors
5. **Optimize ISR Timing:** Use oscilloscope to verify ISR latency

---

## Part 10: Key Files Reference

| File | Purpose |
|------|---------|
| `foc_integration.h` | Public API (FOC_Initialize, FOC_ISR_Handler, etc.) |
| `foc_integration.c` | Core FOC algorithm + SVPWM converter |
| `main_foc.c` | Example main() with DAVE initialization |
| `Generated_Code/*` | MATLAB Embedded Coder output (do NOT modify) |

---

## CRITICAL NOTES

⚠️ **Do NOT modify generated code** - Regenerate from Simulink if needed

⚠️ **Global variable name conflicts** - Multiple generated models use `rtU`/`rtY`. May need to rename in generated headers.

⚠️ **Timestep must match** - Motor Model discrete timestep = 1/ISR_Freq (50 µs for 20 kHz)

⚠️ **Stack size** - FOC_ISR_Handler uses ~500 bytes. Set minimum stack to 2 KB.

⚠️ **Interrupt priority** - VADC ISR must have higher priority than other interrupts.

---

## End of Integration Guide
