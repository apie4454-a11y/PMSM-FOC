/*
 * File: Controllers.c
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

#include "Controllers.h"
#include "rtwtypes.h"
#include "Controllers_private.h"
#include <math.h>
#include "rt_nonfinite.h"
#include <float.h>

/* Block signals (default storage) */
B_Controllers_T Controllers_B;

/* Block states (default storage) */
DW_Controllers_T Controllers_DW;

/* External inputs (root inport signals with default storage) */
ExtU_Controllers_T Controllers_U;

/* External outputs (root outports fed by signals with default storage) */
ExtY_Controllers_T Controllers_Y;

/* Real-time model */
static RT_MODEL_Controllers_T Controllers_M_;
RT_MODEL_Controllers_T *const Controllers_M = &Controllers_M_;
static void rate_scheduler(void);

/*
 *         This function updates active task flag for each subrate.
 *         The function is called at model base rate, hence the
 *         generated code self-manages all its subrates.
 */
static void rate_scheduler(void)
{
  /* Compute which subrates run during the next base time step.  Subrates
   * are an integer multiple of the base rate counter.  Therefore, the subtask
   * counter is reset when it reaches its limit (zero means run).
   */
  (Controllers_M->Timing.TaskCounters.TID[1])++;
  if ((Controllers_M->Timing.TaskCounters.TID[1]) > 9) {/* Sample time: [0.0005s, 0.0s] */
    Controllers_M->Timing.TaskCounters.TID[1] = 0;
  }
}

real_T rt_modd_snf(real_T u0, real_T u1)
{
  real_T y;
  y = u0;
  if (u1 == 0.0) {
    if (u0 == 0.0) {
      y = u1;
    }
  } else if (rtIsNaN(u0) || rtIsNaN(u1) || rtIsInf(u0)) {
    y = (rtNaN);
  } else if (u0 == 0.0) {
    y = 0.0 / u1;
  } else if (rtIsInf(u1)) {
    if ((u1 < 0.0) != (u0 < 0.0)) {
      y = u1;
    }
  } else {
    boolean_T yEq;
    y = fmod(u0, u1);
    yEq = (y == 0.0);
    if ((!yEq) && (u1 > floor(u1))) {
      real_T q;
      q = fabs(u0 / u1);
      yEq = !(fabs(q - floor(q + 0.5)) > DBL_EPSILON * q);
    }

    if (yEq) {
      y = u1 * 0.0;
    } else if ((u0 < 0.0) != (u1 < 0.0)) {
      y += u1;
    }
  }

  return y;
}

/* Model step function */
void Controllers_step(void)
{
  real_T rtb_DeadZone_j;
  real_T rtb_Product2;
  real_T rtb_Product4;
  real_T rtb_Product6;
  real_T rtb_Sin;
  real_T rtb_Sum5;
  real_T rtb_Switch_f;
  real_T rtb_TSamp_i;
  real_T rtb_sqrt3_by_two;
  uint32_T Current_controller_ELAPS_T;
  int8_T tmp;

  /* Outputs for Atomic SubSystem: '<Root>/Controllers' */
  /* Math: '<S4>/Mod' incorporates:
   *  Constant: '<S4>/Constant3'
   *  Constant: '<S4>/Constant8'
   *  Inport: '<Root>/theta_mech'
   *  Product: '<S4>/Product9'
   */
  rtb_Sin = rt_modd_snf(Controllers_U.theta_mech * 11.0, 6.2831853071795862);

  /* Trigonometry: '<S4>/Sin1' */
  rtb_sqrt3_by_two = cos(rtb_Sin);

  /* RateTransition: '<S1>/Rate Transition' */
  if (Controllers_M->Timing.TaskCounters.TID[1] == 0) {
    /* RateTransition: '<S1>/Rate Transition' */
    Controllers_B.RateTransition = Controllers_DW.RateTransition_Buffer0;
  }

  /* End of RateTransition: '<S1>/Rate Transition' */

  /* S-Function (fcgen): '<S1>/Function-Call Generator' incorporates:
   *  SubSystem: '<S1>/Current_controller'
   */
  if (Controllers_DW.Current_controller_RESET_ELAPS_) {
    Current_controller_ELAPS_T = 0U;
  } else {
    Current_controller_ELAPS_T = Controllers_M->Timing.clockTick0 -
      Controllers_DW.Current_controller_PREV_T;
  }

  Controllers_DW.Current_controller_PREV_T = Controllers_M->Timing.clockTick0;
  Controllers_DW.Current_controller_RESET_ELAPS_ = false;

  /* SampleTimeMath: '<S5>/TSamp' incorporates:
   *  Constant: '<S2>/Constant3'
   *  Inport: '<Root>/theta_mech'
   *  Product: '<S2>/Product5'
   *
   * About '<S5>/TSamp':
   *  y = u * K where K = 1 / ( w * Ts )
   */
  rtb_TSamp_i = Controllers_U.theta_mech * 11.0 / ((real_T)
    Current_controller_ELAPS_T * 5.0E-5);

  /* Sum: '<S5>/Diff' incorporates:
   *  UnitDelay: '<S5>/UD'
   *
   * Block description for '<S5>/Diff':
   *
   *  Add in CPU
   *
   * Block description for '<S5>/UD':
   *
   *  Store in Global RAM
   */
  rtb_Switch_f = rtb_TSamp_i - Controllers_DW.UD_DSTATE_c;

  /* Product: '<S2>/Product2' incorporates:
   *  Gain: '<S2>/Gain8'
   *  Inport: '<Root>/iq_motor'
   */
  rtb_Product2 = 0.002 * rtb_Switch_f * Controllers_U.iq_motor;

  /* Product: '<S2>/Product4' incorporates:
   *  Gain: '<S2>/Gain11'
   *  Inport: '<Root>/id_motor'
   */
  rtb_Product4 = 0.002 * rtb_Switch_f * Controllers_U.id_motor;

  /* Product: '<S2>/Product6' */
  rtb_Product6 = rtb_Switch_f * Controllers_ConstB.max_flux;

  /* Gain: '<S46>/Proportional Gain' incorporates:
   *  Constant: '<S2>/id_ref'
   *  Inport: '<Root>/id_motor'
   *  Sum: '<S2>/Sum'
   */
  rtb_DeadZone_j = (0.0 - Controllers_U.id_motor) * 25.132741228718345;

  /* Sum: '<S51>/Sum Fdbk' */
  rtb_Sum5 = rtb_DeadZone_j + Controllers_DW.Integrator_DSTATE_l;

  /* DeadZone: '<S34>/DeadZone' */
  if (rtb_Sum5 >= (rtMinusInf)) {
    rtb_Sum5 = 0.0;
  }

  /* End of DeadZone: '<S34>/DeadZone' */

  /* Gain: '<S38>/Integral Gain' incorporates:
   *  Constant: '<S2>/id_ref'
   *  Inport: '<Root>/id_motor'
   *  Sum: '<S2>/Sum'
   */
  rtb_Switch_f = (0.0 - Controllers_U.id_motor) * 35185.83772020568;

  /* Switch: '<S32>/Switch2' incorporates:
   *  Constant: '<S32>/Clamping_zero'
   *  Constant: '<S32>/Constant3'
   *  Constant: '<S32>/Constant4'
   *  RelationalOperator: '<S32>/fix for DT propagation issue1'
   */
  if (rtb_Switch_f > 0.0) {
    tmp = 1;
  } else {
    tmp = -1;
  }

  /* Switch: '<S32>/Switch' incorporates:
   *  Constant: '<S32>/Clamping_zero'
   *  Constant: '<S32>/Constant1'
   *  Logic: '<S32>/AND3'
   *  RelationalOperator: '<S32>/Equal1'
   *  RelationalOperator: '<S32>/Relational Operator'
   *  Switch: '<S32>/Switch1'
   *  Switch: '<S32>/Switch2'
   */
  if ((rtb_Sum5 != 0.0) && (tmp == -1)) {
    rtb_Switch_f = 0.0;
  }

  /* DiscreteIntegrator: '<S41>/Integrator' incorporates:
   *  Constant: '<S2>/Constant'
   *  Product: '<S54>/Uintegral*Ts Prod Out'
   *  Switch: '<S32>/Switch'
   */
  Controllers_DW.Integrator_DSTATE_l += rtb_Switch_f * 5.0E-5;

  /* DiscreteIntegrator: '<S41>/Integrator' */
  if (Controllers_DW.Integrator_DSTATE_l >= 18.0) {
    /* DiscreteIntegrator: '<S41>/Integrator' */
    Controllers_DW.Integrator_DSTATE_l = 18.0;
  } else if (Controllers_DW.Integrator_DSTATE_l <= -18.0) {
    /* DiscreteIntegrator: '<S41>/Integrator' */
    Controllers_DW.Integrator_DSTATE_l = -18.0;
  }

  /* Sum: '<S2>/Sum2' incorporates:
   *  Sum: '<S50>/Sum'
   */
  rtb_Switch_f = (rtb_DeadZone_j + Controllers_DW.Integrator_DSTATE_l) -
    rtb_Product2;

  /* Saturate: '<S2>/Saturation' */
  if (rtb_Switch_f > 18.0) {
    /* Saturate: '<S2>/Saturation' */
    rtb_Switch_f = 18.0;
  } else if (rtb_Switch_f < -18.0) {
    /* Saturate: '<S2>/Saturation' */
    rtb_Switch_f = -18.0;
  }

  /* End of Saturate: '<S2>/Saturation' */

  /* Product: '<S2>/Divide' */
  rtb_DeadZone_j = Controllers_B.RateTransition / Controllers_ConstB.Product1;

  /* Saturate: '<S2>/limited_to_+-1' */
  if (rtb_DeadZone_j > 1.0) {
    rtb_DeadZone_j = 1.0;
  } else if (rtb_DeadZone_j < -1.0) {
    rtb_DeadZone_j = -1.0;
  }

  /* Sum: '<S2>/Sum1' incorporates:
   *  Inport: '<Root>/iq_motor'
   *  Saturate: '<S2>/limited_to_+-1'
   */
  rtb_Product2 = rtb_DeadZone_j - Controllers_U.iq_motor;

  /* Gain: '<S96>/Proportional Gain' */
  rtb_Sum5 = 25.132741228718345 * rtb_Product2;

  /* Sum: '<S101>/Sum Fdbk' */
  rtb_DeadZone_j = rtb_Sum5 + Controllers_DW.Integrator_DSTATE_e;

  /* DeadZone: '<S84>/DeadZone' */
  if (rtb_DeadZone_j >= (rtMinusInf)) {
    rtb_DeadZone_j = 0.0;
  }

  /* End of DeadZone: '<S84>/DeadZone' */

  /* Gain: '<S88>/Integral Gain' */
  rtb_Product2 *= 35185.83772020568;

  /* Switch: '<S82>/Switch2' incorporates:
   *  Constant: '<S82>/Clamping_zero'
   *  Constant: '<S82>/Constant3'
   *  Constant: '<S82>/Constant4'
   *  RelationalOperator: '<S82>/fix for DT propagation issue1'
   */
  if (rtb_Product2 > 0.0) {
    tmp = 1;
  } else {
    tmp = -1;
  }

  /* Switch: '<S82>/Switch' incorporates:
   *  Constant: '<S82>/Clamping_zero'
   *  Constant: '<S82>/Constant1'
   *  Logic: '<S82>/AND3'
   *  RelationalOperator: '<S82>/Equal1'
   *  RelationalOperator: '<S82>/Relational Operator'
   *  Switch: '<S82>/Switch1'
   *  Switch: '<S82>/Switch2'
   */
  if ((rtb_DeadZone_j != 0.0) && (tmp == -1)) {
    rtb_Product2 = 0.0;
  }

  /* DiscreteIntegrator: '<S91>/Integrator' incorporates:
   *  Constant: '<S2>/Constant2'
   *  Product: '<S104>/Uintegral*Ts Prod Out'
   *  Switch: '<S82>/Switch'
   */
  Controllers_DW.Integrator_DSTATE_e += rtb_Product2 * 5.0E-5;

  /* DiscreteIntegrator: '<S91>/Integrator' */
  if (Controllers_DW.Integrator_DSTATE_e >= 18.0) {
    /* DiscreteIntegrator: '<S91>/Integrator' */
    Controllers_DW.Integrator_DSTATE_e = 18.0;
  } else if (Controllers_DW.Integrator_DSTATE_e <= -18.0) {
    /* DiscreteIntegrator: '<S91>/Integrator' */
    Controllers_DW.Integrator_DSTATE_e = -18.0;
  }

  /* Sum: '<S2>/Sum5' incorporates:
   *  Sum: '<S100>/Sum'
   */
  rtb_Product4 = ((rtb_Sum5 + Controllers_DW.Integrator_DSTATE_e) + rtb_Product4)
    + rtb_Product6;

  /* Saturate: '<S2>/limited_to_+-18' */
  if (rtb_Product4 > 18.0) {
    /* Saturate: '<S2>/limited_to_+-18' */
    rtb_Product4 = 18.0;
  } else if (rtb_Product4 < -18.0) {
    /* Saturate: '<S2>/limited_to_+-18' */
    rtb_Product4 = -18.0;
  }

  /* End of Saturate: '<S2>/limited_to_+-18' */

  /* Update for UnitDelay: '<S5>/UD'
   *
   * Block description for '<S5>/UD':
   *
   *  Store in Global RAM
   */
  Controllers_DW.UD_DSTATE_c = rtb_TSamp_i;

  /* End of Outputs for S-Function (fcgen): '<S1>/Function-Call Generator' */

  /* Trigonometry: '<S4>/Sin' */
  rtb_Sin = sin(rtb_Sin);

  /* Sum: '<S4>/Minus' incorporates:
   *  Product: '<S4>/Product'
   *  Product: '<S4>/Product5'
   */
  Controllers_Y.Va = rtb_Switch_f * rtb_sqrt3_by_two - rtb_Product4 * rtb_Sin;

  /* Gain: '<S166>/one_by_two' */
  rtb_TSamp_i = 0.5 * Controllers_Y.Va;

  /* Gain: '<S166>/sqrt3_by_two' incorporates:
   *  Product: '<S4>/Product7'
   *  Product: '<S4>/Product8'
   *  Sum: '<S4>/Minus1'
   */
  rtb_sqrt3_by_two = (rtb_Switch_f * rtb_Sin + rtb_Product4 * rtb_sqrt3_by_two) *
    0.8660254037844386;
  if (Controllers_M->Timing.TaskCounters.TID[1] == 0) {
    int8_T tmp_0;

    /* S-Function (fcgen): '<S1>/Function-Call Generator1' incorporates:
     *  SubSystem: '<S1>/Speed_controller'
     */
    if (Controllers_DW.Speed_controller_RESET_ELAPS_T) {
      Current_controller_ELAPS_T = 0U;
    } else {
      Current_controller_ELAPS_T = Controllers_M->Timing.clockTick1 -
        Controllers_DW.Speed_controller_PREV_T;
    }

    Controllers_DW.Speed_controller_PREV_T = Controllers_M->Timing.clockTick1;
    Controllers_DW.Speed_controller_RESET_ELAPS_T = false;

    /* SampleTimeMath: '<S108>/TSamp' incorporates:
     *  Inport: '<Root>/theta_mech'
     *
     * About '<S108>/TSamp':
     *  y = u * K where K = 1 / ( w * Ts )
     */
    rtb_Sin = Controllers_U.theta_mech / ((real_T)Current_controller_ELAPS_T
      * 0.0005);

    /* Gain: '<S3>/rpm_to_rad//s' incorporates:
     *  Gain: '<S3>/rad//s to rpm2'
     *  Inport: '<Root>/rpm_ref'
     *  Sum: '<S108>/Diff'
     *  Sum: '<S3>/Sum2'
     *  UnitDelay: '<S108>/UD'
     *
     * Block description for '<S108>/Diff':
     *
     *  Add in CPU
     *
     * Block description for '<S108>/UD':
     *
     *  Store in Global RAM
     */
    rtb_Switch_f = (Controllers_U.rpm_ramp - (rtb_Sin - Controllers_DW.UD_DSTATE)
                    * 9.5492965855137211) * 0.10471975511965977;

    /* Sum: '<S158>/Sum' incorporates:
     *  DiscreteIntegrator: '<S149>/Integrator'
     *  Gain: '<S154>/Proportional Gain'
     */
    rtb_Product4 = 0.0047752208334564854 * rtb_Switch_f +
      Controllers_DW.Integrator_DSTATE;

    /* Saturate: '<S156>/Saturation' incorporates:
     *  DeadZone: '<S142>/DeadZone'
     */
    if (rtb_Product4 > 0.1) {
      rtb_Product6 = 0.1;
      rtb_Product4 -= 0.1;
    } else {
      if (rtb_Product4 < -0.05) {
        rtb_Product6 = -0.05;
      } else {
        rtb_Product6 = rtb_Product4;
      }

      if (rtb_Product4 >= -0.05) {
        rtb_Product4 = 0.0;
      } else {
        rtb_Product4 -= -0.05;
      }
    }

    /* End of Saturate: '<S156>/Saturation' */

    /* Gain: '<S146>/Integral Gain' */
    rtb_Switch_f *= 0.056548667764616284;

    /* Update for UnitDelay: '<S108>/UD'
     *
     * Block description for '<S108>/UD':
     *
     *  Store in Global RAM
     */
    Controllers_DW.UD_DSTATE = rtb_Sin;

    /* Switch: '<S140>/Switch1' incorporates:
     *  Constant: '<S140>/Clamping_zero'
     *  Constant: '<S140>/Constant'
     *  Constant: '<S140>/Constant2'
     *  RelationalOperator: '<S140>/fix for DT propagation issue'
     */
    if (rtb_Product4 > 0.0) {
      tmp = 1;
    } else {
      tmp = -1;
    }

    /* Switch: '<S140>/Switch2' incorporates:
     *  Constant: '<S140>/Clamping_zero'
     *  Constant: '<S140>/Constant3'
     *  Constant: '<S140>/Constant4'
     *  RelationalOperator: '<S140>/fix for DT propagation issue1'
     */
    if (rtb_Switch_f > 0.0) {
      tmp_0 = 1;
    } else {
      tmp_0 = -1;
    }

    /* Switch: '<S140>/Switch' incorporates:
     *  Constant: '<S140>/Clamping_zero'
     *  Constant: '<S140>/Constant1'
     *  Logic: '<S140>/AND3'
     *  RelationalOperator: '<S140>/Equal1'
     *  RelationalOperator: '<S140>/Relational Operator'
     *  Switch: '<S140>/Switch1'
     *  Switch: '<S140>/Switch2'
     */
    if ((rtb_Product4 != 0.0) && (tmp == tmp_0)) {
      rtb_Switch_f = 0.0;
    }

    /* Update for DiscreteIntegrator: '<S149>/Integrator' incorporates:
     *  Constant: '<S3>/Constant'
     *  Product: '<S162>/Uintegral*Ts Prod Out'
     *  Switch: '<S140>/Switch'
     */
    Controllers_DW.Integrator_DSTATE += rtb_Switch_f * 0.0005;
    if (Controllers_DW.Integrator_DSTATE >= 0.1) {
      Controllers_DW.Integrator_DSTATE = 0.1;
    } else if (Controllers_DW.Integrator_DSTATE <= 0.0) {
      Controllers_DW.Integrator_DSTATE = 0.0;
    }

    /* End of Update for DiscreteIntegrator: '<S149>/Integrator' */

    /* Saturate: '<S3>/requested_torque_limited_to_0.0586' */
    if (rtb_Product6 > 0.0586) {
      /* Update for RateTransition: '<S1>/Rate Transition' */
      Controllers_DW.RateTransition_Buffer0 = 0.0586;
    } else {
      /* Update for RateTransition: '<S1>/Rate Transition' */
      Controllers_DW.RateTransition_Buffer0 = rtb_Product6;
    }

    /* End of Saturate: '<S3>/requested_torque_limited_to_0.0586' */
    /* End of Outputs for S-Function (fcgen): '<S1>/Function-Call Generator1' */
  }

  /* Outport: '<Root>/Vb' incorporates:
   *  Sum: '<S166>/add_b'
   */
  Controllers_Y.Vb = rtb_sqrt3_by_two - rtb_TSamp_i;

  /* Outport: '<Root>/Vc' incorporates:
   *  Sum: '<S166>/add_c'
   */
  Controllers_Y.Vc = (0.0 - rtb_TSamp_i) - rtb_sqrt3_by_two;

  /* End of Outputs for SubSystem: '<Root>/Controllers' */

  /* Update absolute time for base rate */
  /* The "clockTick0" counts the number of times the code of this task has
   * been executed. The resolution of this integer timer is 5.0E-5, which is the step size
   * of the task. Size of "clockTick0" ensures timer will not overflow during the
   * application lifespan selected.
   */
  Controllers_M->Timing.clockTick0++;
  if (Controllers_M->Timing.TaskCounters.TID[1] == 0) {
    /* Update absolute timer for sample time: [0.0005s, 0.0s] */
    /* The "clockTick1" counts the number of times the code of this task has
     * been executed. The resolution of this integer timer is 0.0005, which is the step size
     * of the task. Size of "clockTick1" ensures timer will not overflow during the
     * application lifespan selected.
     */
    Controllers_M->Timing.clockTick1++;
  }

  rate_scheduler();
}

/* Model initialize function */
void Controllers_initialize(void)
{
  /* Registration code */

  /* initialize non-finites */
  rt_InitInfAndNaN(sizeof(real_T));

  /* Enable for Atomic SubSystem: '<Root>/Controllers' */
  /* Enable for S-Function (fcgen): '<S1>/Function-Call Generator' incorporates:
   *  SubSystem: '<S1>/Current_controller'
   */
  Controllers_DW.Current_controller_RESET_ELAPS_ = true;

  /* End of Enable for S-Function (fcgen): '<S1>/Function-Call Generator' */

  /* Enable for S-Function (fcgen): '<S1>/Function-Call Generator1' incorporates:
   *  SubSystem: '<S1>/Speed_controller'
   */
  Controllers_DW.Speed_controller_RESET_ELAPS_T = true;

  /* End of Enable for S-Function (fcgen): '<S1>/Function-Call Generator1' */
  /* End of Enable for SubSystem: '<Root>/Controllers' */
}

/* Model terminate function */
void Controllers_terminate(void)
{
  /* (no terminate code required) */
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
