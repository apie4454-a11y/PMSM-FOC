/*
 * File: Controllers.h
 *
 * Code generated for Simulink model 'Controllers'.
 *
 * Model version                  : 1.263
 * Simulink Coder version         : 9.8 (R2022b) 13-May-2022
 * C/C++ source code generated on : Tue Oct  6 16:37:01 2026
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: ARM Compatible->ARM Cortex-M
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#ifndef RTW_HEADER_Controllers_h_
#define RTW_HEADER_Controllers_h_
#ifndef Controllers_COMMON_INCLUDES_
#define Controllers_COMMON_INCLUDES_
#include "rtwtypes.h"
#endif                                 /* Controllers_COMMON_INCLUDES_ */

#include "Controllers_types.h"
#include "rtGetInf.h"
#include "rt_nonfinite.h"

/* Macros for accessing real-time model data structure */
#ifndef rtmGetErrorStatus
#define rtmGetErrorStatus(rtm)         ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
#define rtmSetErrorStatus(rtm, val)    ((rtm)->errorStatus = (val))
#endif

/* Block signals (default storage) */
typedef struct {
  real_T RateTransition;               /* '<S1>/Rate Transition' */
} B_Controllers_T;

/* Block states (default storage) for system '<Root>' */
typedef struct {
  real_T UD_DSTATE;                    /* '<S108>/UD' */
  real_T Integrator_DSTATE;            /* '<S149>/Integrator' */
  real_T UD_DSTATE_c;                  /* '<S5>/UD' */
  real_T Integrator_DSTATE_l;          /* '<S41>/Integrator' */
  real_T Integrator_DSTATE_e;          /* '<S91>/Integrator' */
  real_T RateTransition_Buffer0;       /* '<S1>/Rate Transition' */
  uint32_T Speed_controller_PREV_T;    /* '<S1>/Speed_controller' */
  uint32_T Current_controller_PREV_T;  /* '<S1>/Current_controller' */
  boolean_T Speed_controller_RESET_ELAPS_T;/* '<S1>/Speed_controller' */
  boolean_T Current_controller_RESET_ELAPS_;/* '<S1>/Current_controller' */
} DW_Controllers_T;

/* Invariant block signals (default storage) */
typedef struct {
  const real_T Product3;               /* '<S2>/Product3' */
  const real_T max_flux;               /* '<S2>/Divide1' */
  const real_T Gain;                   /* '<S2>/Gain' */
  const real_T Product1;               /* '<S2>/Product1' */
} ConstB_Controllers_T;

/* External inputs (root inport signals with default storage) */
typedef struct {
  real_T rpm_ramp;                     /* '<Root>/rpm_ref' */
  real_T id_motor;                     /* '<Root>/id_motor' */
  real_T iq_motor;                     /* '<Root>/iq_motor' */
  real_T theta_mech;                   /* '<Root>/theta_mech' */
} ExtU_Controllers_T;

/* External outputs (root outports fed by signals with default storage) */
typedef struct {
  real_T Va;                           /* '<Root>/Va' */
  real_T Vb;                           /* '<Root>/Vb' */
  real_T Vc;                           /* '<Root>/Vc' */
} ExtY_Controllers_T;

/* Real-time Model Data Structure */
struct tag_RTM_Controllers_T {
  const char_T * volatile errorStatus;

  /*
   * Timing:
   * The following substructure contains information regarding
   * the timing information for the model.
   */
  struct {
    uint32_T clockTick0;
    uint32_T clockTick1;
    struct {
      uint8_T TID[2];
    } TaskCounters;
  } Timing;
};

/* Block signals (default storage) */
extern B_Controllers_T Controllers_B;

/* Block states (default storage) */
extern DW_Controllers_T Controllers_DW;

/* External inputs (root inport signals with default storage) */
extern ExtU_Controllers_T Controllers_U;

/* External outputs (root outports fed by signals with default storage) */
extern ExtY_Controllers_T Controllers_Y;
extern const ConstB_Controllers_T Controllers_ConstB;/* constant block i/o */

/* Model entry point functions */
extern void Controllers_initialize(void);
extern void Controllers_step(void);
extern void Controllers_terminate(void);

/* Real-time Model object */
extern RT_MODEL_Controllers_T *const Controllers_M;

/*-
 * These blocks were eliminated from the model due to optimizations:
 *
 * Block '<S5>/Data Type Duplicate' : Unused code path elimination
 * Block '<S108>/Data Type Duplicate' : Unused code path elimination
 * Block '<S109>/1//T' : Unused code path elimination
 * Block '<S109>/Constant' : Unused code path elimination
 * Block '<S111>/Avoid Divide by Zero' : Unused code path elimination
 * Block '<S111>/MinMax' : Unused code path elimination
 * Block '<S111>/Minimum sampling to time constant ratio' : Unused code path elimination
 * Block '<S111>/Probe' : Unused code path elimination
 * Block '<S111>/Time constant' : Unused code path elimination
 * Block '<S109>/Gain' : Unused code path elimination
 * Block '<S115>/Integrator' : Unused code path elimination
 * Block '<S115>/Saturation' : Unused code path elimination
 * Block '<S109>/Sum1' : Unused code path elimination
 * Block '<S109>/[A,B]' : Unused code path elimination
 * Block '<S3>/rad//s to rpm3' : Unused code path elimination
 * Block '<S166>/Data Type Duplicate' : Unused code path elimination
 * Block '<S48>/Saturation' : Eliminated Saturate block
 * Block '<S98>/Saturation' : Eliminated Saturate block
 */

/*-
 * The generated code includes comments that allow you to trace directly
 * back to the appropriate location in the model.  The basic format
 * is <system>/block_name, where system is the system number (uniquely
 * assigned by Simulink) and block_name is the name of the block.
 *
 * Note that this particular code originates from a subsystem build,
 * and has its own system numbers different from the parent model.
 * Refer to the system hierarchy for this subsystem below, and use the
 * MATLAB hilite_system command to trace the generated code back
 * to the parent model.  For example,
 *
 * hilite_system('simulation_basic/Controllers')    - opens subsystem simulation_basic/Controllers
 * hilite_system('simulation_basic/Controllers/Kp') - opens and selects block Kp
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'simulation_basic'
 * '<S1>'   : 'simulation_basic/Controllers'
 * '<S2>'   : 'simulation_basic/Controllers/Current_controller'
 * '<S3>'   : 'simulation_basic/Controllers/Speed_controller'
 * '<S4>'   : 'simulation_basic/Controllers/Vdq_to_Vabc'
 * '<S5>'   : 'simulation_basic/Controllers/Current_controller/Discrete Derivative'
 * '<S6>'   : 'simulation_basic/Controllers/Current_controller/id_controller'
 * '<S7>'   : 'simulation_basic/Controllers/Current_controller/iq_controller'
 * '<S8>'   : 'simulation_basic/Controllers/Current_controller/id_controller/Anti-windup'
 * '<S9>'   : 'simulation_basic/Controllers/Current_controller/id_controller/D Gain'
 * '<S10>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Filter'
 * '<S11>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Filter ICs'
 * '<S12>'  : 'simulation_basic/Controllers/Current_controller/id_controller/I Gain'
 * '<S13>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Ideal P Gain'
 * '<S14>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Ideal P Gain Fdbk'
 * '<S15>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Integrator'
 * '<S16>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Integrator ICs'
 * '<S17>'  : 'simulation_basic/Controllers/Current_controller/id_controller/N Copy'
 * '<S18>'  : 'simulation_basic/Controllers/Current_controller/id_controller/N Gain'
 * '<S19>'  : 'simulation_basic/Controllers/Current_controller/id_controller/P Copy'
 * '<S20>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Parallel P Gain'
 * '<S21>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Reset Signal'
 * '<S22>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Saturation'
 * '<S23>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Saturation Fdbk'
 * '<S24>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Sum'
 * '<S25>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Sum Fdbk'
 * '<S26>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Tracking Mode'
 * '<S27>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Tracking Mode Sum'
 * '<S28>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Tsamp - Integral'
 * '<S29>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Tsamp - Ngain'
 * '<S30>'  : 'simulation_basic/Controllers/Current_controller/id_controller/postSat Signal'
 * '<S31>'  : 'simulation_basic/Controllers/Current_controller/id_controller/preSat Signal'
 * '<S32>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Anti-windup/Disc. Clamping Parallel'
 * '<S33>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Anti-windup/Disc. Clamping Parallel/Dead Zone'
 * '<S34>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Anti-windup/Disc. Clamping Parallel/Dead Zone/Enabled'
 * '<S35>'  : 'simulation_basic/Controllers/Current_controller/id_controller/D Gain/Disabled'
 * '<S36>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Filter/Disabled'
 * '<S37>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Filter ICs/Disabled'
 * '<S38>'  : 'simulation_basic/Controllers/Current_controller/id_controller/I Gain/Internal Parameters'
 * '<S39>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Ideal P Gain/Passthrough'
 * '<S40>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Ideal P Gain Fdbk/Passthrough'
 * '<S41>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Integrator/Discrete'
 * '<S42>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Integrator ICs/Internal IC'
 * '<S43>'  : 'simulation_basic/Controllers/Current_controller/id_controller/N Copy/Disabled wSignal Specification'
 * '<S44>'  : 'simulation_basic/Controllers/Current_controller/id_controller/N Gain/Disabled'
 * '<S45>'  : 'simulation_basic/Controllers/Current_controller/id_controller/P Copy/Disabled'
 * '<S46>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Parallel P Gain/Internal Parameters'
 * '<S47>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Reset Signal/Disabled'
 * '<S48>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Saturation/Enabled'
 * '<S49>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Saturation Fdbk/Passthrough'
 * '<S50>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Sum/Sum_PI'
 * '<S51>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Sum Fdbk/Enabled'
 * '<S52>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Tracking Mode/Disabled'
 * '<S53>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Tracking Mode Sum/Passthrough'
 * '<S54>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Tsamp - Integral/External Ts'
 * '<S55>'  : 'simulation_basic/Controllers/Current_controller/id_controller/Tsamp - Ngain/Passthrough'
 * '<S56>'  : 'simulation_basic/Controllers/Current_controller/id_controller/postSat Signal/Feedback_Path'
 * '<S57>'  : 'simulation_basic/Controllers/Current_controller/id_controller/preSat Signal/Feedback_Path'
 * '<S58>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Anti-windup'
 * '<S59>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/D Gain'
 * '<S60>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Filter'
 * '<S61>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Filter ICs'
 * '<S62>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/I Gain'
 * '<S63>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Ideal P Gain'
 * '<S64>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Ideal P Gain Fdbk'
 * '<S65>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Integrator'
 * '<S66>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Integrator ICs'
 * '<S67>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/N Copy'
 * '<S68>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/N Gain'
 * '<S69>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/P Copy'
 * '<S70>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Parallel P Gain'
 * '<S71>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Reset Signal'
 * '<S72>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Saturation'
 * '<S73>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Saturation Fdbk'
 * '<S74>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Sum'
 * '<S75>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Sum Fdbk'
 * '<S76>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Tracking Mode'
 * '<S77>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Tracking Mode Sum'
 * '<S78>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Tsamp - Integral'
 * '<S79>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Tsamp - Ngain'
 * '<S80>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/postSat Signal'
 * '<S81>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/preSat Signal'
 * '<S82>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Anti-windup/Disc. Clamping Parallel'
 * '<S83>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Anti-windup/Disc. Clamping Parallel/Dead Zone'
 * '<S84>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Anti-windup/Disc. Clamping Parallel/Dead Zone/Enabled'
 * '<S85>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/D Gain/Disabled'
 * '<S86>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Filter/Disabled'
 * '<S87>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Filter ICs/Disabled'
 * '<S88>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/I Gain/Internal Parameters'
 * '<S89>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Ideal P Gain/Passthrough'
 * '<S90>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Ideal P Gain Fdbk/Passthrough'
 * '<S91>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Integrator/Discrete'
 * '<S92>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Integrator ICs/Internal IC'
 * '<S93>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/N Copy/Disabled wSignal Specification'
 * '<S94>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/N Gain/Disabled'
 * '<S95>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/P Copy/Disabled'
 * '<S96>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Parallel P Gain/Internal Parameters'
 * '<S97>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Reset Signal/Disabled'
 * '<S98>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Saturation/Enabled'
 * '<S99>'  : 'simulation_basic/Controllers/Current_controller/iq_controller/Saturation Fdbk/Passthrough'
 * '<S100>' : 'simulation_basic/Controllers/Current_controller/iq_controller/Sum/Sum_PI'
 * '<S101>' : 'simulation_basic/Controllers/Current_controller/iq_controller/Sum Fdbk/Enabled'
 * '<S102>' : 'simulation_basic/Controllers/Current_controller/iq_controller/Tracking Mode/Disabled'
 * '<S103>' : 'simulation_basic/Controllers/Current_controller/iq_controller/Tracking Mode Sum/Passthrough'
 * '<S104>' : 'simulation_basic/Controllers/Current_controller/iq_controller/Tsamp - Integral/External Ts'
 * '<S105>' : 'simulation_basic/Controllers/Current_controller/iq_controller/Tsamp - Ngain/Passthrough'
 * '<S106>' : 'simulation_basic/Controllers/Current_controller/iq_controller/postSat Signal/Feedback_Path'
 * '<S107>' : 'simulation_basic/Controllers/Current_controller/iq_controller/preSat Signal/Feedback_Path'
 * '<S108>' : 'simulation_basic/Controllers/Speed_controller/Discrete Derivative'
 * '<S109>' : 'simulation_basic/Controllers/Speed_controller/Filtered Derivative (Discrete or Continuous)'
 * '<S110>' : 'simulation_basic/Controllers/Speed_controller/speed_controller'
 * '<S111>' : 'simulation_basic/Controllers/Speed_controller/Filtered Derivative (Discrete or Continuous)/Enable//disable time constant'
 * '<S112>' : 'simulation_basic/Controllers/Speed_controller/Filtered Derivative (Discrete or Continuous)/Initialization'
 * '<S113>' : 'simulation_basic/Controllers/Speed_controller/Filtered Derivative (Discrete or Continuous)/Integrator (Discrete or Continuous)'
 * '<S114>' : 'simulation_basic/Controllers/Speed_controller/Filtered Derivative (Discrete or Continuous)/Initialization/Init_u'
 * '<S115>' : 'simulation_basic/Controllers/Speed_controller/Filtered Derivative (Discrete or Continuous)/Integrator (Discrete or Continuous)/Discrete'
 * '<S116>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Anti-windup'
 * '<S117>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/D Gain'
 * '<S118>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Filter'
 * '<S119>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Filter ICs'
 * '<S120>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/I Gain'
 * '<S121>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Ideal P Gain'
 * '<S122>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Ideal P Gain Fdbk'
 * '<S123>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Integrator'
 * '<S124>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Integrator ICs'
 * '<S125>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/N Copy'
 * '<S126>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/N Gain'
 * '<S127>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/P Copy'
 * '<S128>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Parallel P Gain'
 * '<S129>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Reset Signal'
 * '<S130>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Saturation'
 * '<S131>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Saturation Fdbk'
 * '<S132>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Sum'
 * '<S133>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Sum Fdbk'
 * '<S134>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Tracking Mode'
 * '<S135>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Tracking Mode Sum'
 * '<S136>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Tsamp - Integral'
 * '<S137>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Tsamp - Ngain'
 * '<S138>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/postSat Signal'
 * '<S139>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/preSat Signal'
 * '<S140>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Anti-windup/Disc. Clamping Parallel'
 * '<S141>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Anti-windup/Disc. Clamping Parallel/Dead Zone'
 * '<S142>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Anti-windup/Disc. Clamping Parallel/Dead Zone/Enabled'
 * '<S143>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/D Gain/Disabled'
 * '<S144>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Filter/Disabled'
 * '<S145>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Filter ICs/Disabled'
 * '<S146>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/I Gain/Internal Parameters'
 * '<S147>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Ideal P Gain/Passthrough'
 * '<S148>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Ideal P Gain Fdbk/Disabled'
 * '<S149>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Integrator/Discrete'
 * '<S150>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Integrator ICs/Internal IC'
 * '<S151>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/N Copy/Disabled wSignal Specification'
 * '<S152>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/N Gain/Disabled'
 * '<S153>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/P Copy/Disabled'
 * '<S154>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Parallel P Gain/Internal Parameters'
 * '<S155>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Reset Signal/Disabled'
 * '<S156>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Saturation/Enabled'
 * '<S157>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Saturation Fdbk/Disabled'
 * '<S158>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Sum/Sum_PI'
 * '<S159>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Sum Fdbk/Disabled'
 * '<S160>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Tracking Mode/Disabled'
 * '<S161>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Tracking Mode Sum/Passthrough'
 * '<S162>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Tsamp - Integral/External Ts'
 * '<S163>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/Tsamp - Ngain/Passthrough'
 * '<S164>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/postSat Signal/Forward_Path'
 * '<S165>' : 'simulation_basic/Controllers/Speed_controller/speed_controller/preSat Signal/Forward_Path'
 * '<S166>' : 'simulation_basic/Controllers/Vdq_to_Vabc/Inverse Clarke Transform'
 */
#endif                                 /* RTW_HEADER_Controllers_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
