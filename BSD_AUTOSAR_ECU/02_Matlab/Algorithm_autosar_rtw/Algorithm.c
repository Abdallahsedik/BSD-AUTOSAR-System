/*
 * File: Algorithm.c
 *
 * Code generated for Simulink model 'Algorithm'.
 *
 * Model version                  : 1.26
 * Simulink Coder version         : 24.1 (R2024a) 19-Nov-2023
 * C/C++ source code generated on : Fri Dec 25 20:34:27 2026
 *
 * Target selection: autosar.tlc
 * Embedded hardware selection: Intel->x86-64 (Windows64)
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#include "Algorithm.h"
#include "Rte_Type.h"

/* Model step function */
void RE_Algorithm_Run(void)
{
  BSDState_T UnitDelay_DSTATE;
  BSDState_T UnitDelay_DSTATE_n;

  /* Outputs for Atomic SubSystem: '<Root>/RE_Algorithm_Run' */
  /* Switch: '<S2>/Sw_Is_suppress' incorporates:
   *  Constant: '<S2>/BSD_CLEAR2'
   *  Constant: '<S3>/BSD_CLEAR1'
   *  Constant: '<S5>/Constant'
   *  Constant: '<S6>/Constant'
   *  Inport generated from: '<Root>/Bus Element In10'
   *  Inport generated from: '<Root>/Vehicle_Speed'
   *  Logic: '<S2>/Is_suppress'
   *  RelationalOperator: '<S5>/Compare'
   *  RelationalOperator: '<S6>/Compare'
   *  Switch: '<S3>/Sw_Is_suppress'
   *  UnitDelay: '<S2>/Unit Delay'
   *  UnitDelay: '<S3>/Unit Delay'
   */
  if ((Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_Vehicle_Speed() > 100.0F) ||
      (Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_Speed_Status() ==
       SIGNAL_FAIL)) {
    UnitDelay_DSTATE = BSD_CLEAR;
    UnitDelay_DSTATE_n = BSD_CLEAR;
  } else {
    /* Switch: '<S2>/Sw_B_In_zone_L' incorporates:
     *  Constant: '<S2>/WARNING'
     *  UnitDelay: '<S2>/Unit Delay'
     */
    UnitDelay_DSTATE = BSD_WARNING;

    /* Switch: '<S3>/Sw_B_In_zone_R' incorporates:
     *  Constant: '<S3>/BSD_CLEAR2'
     *  UnitDelay: '<S3>/Unit Delay'
     */
    UnitDelay_DSTATE_n = BSD_WARNING;
  }

  /* End of Switch: '<S2>/Sw_Is_suppress' */
  /* End of Outputs for SubSystem: '<Root>/RE_Algorithm_Run' */

  /* Outport generated from: '<Root>/Bus Element Out2' incorporates:
   *  UnitDelay: '<S3>/Unit Delay'
   */
  Rte_IWrite_RE_Algorithm_Run_PPort_AlgorithmState_BSD_State_Right
    (UnitDelay_DSTATE_n);

  /* Outport generated from: '<Root>/Bus Element Out3' incorporates:
   *  UnitDelay: '<S2>/Unit Delay'
   */
  Rte_IWrite_RE_Algorithm_Run_PPort_AlgorithmState_BSD_State_Left
    (UnitDelay_DSTATE);
}

/* Model initialize function */
void Algorithm_Init(void)
{
  /* (no initialization code required) */
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
