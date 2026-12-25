/*
 * File: Algorithm.c
 *
 * Code generated for Simulink model 'Algorithm'.
 *
 * Model version                  : 1.27
 * Simulink Coder version         : 24.1 (R2024a) 19-Nov-2023
 * C/C++ source code generated on : Fri Dec 25 22:10:06 2026
 *
 * Target selection: autosar.tlc
 * Embedded hardware selection: Intel->x86-64 (Windows64)
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#include "Algorithm.h"
#include "Rte_Type.h"

/* PublicStructure Variables for Internal Data */
ARID_DEF_Algorithm_T Algorithm_ARID_DEF;/* '<S2>/Unit Delay' */

/* Model step function */
void RE_Algorithm_Run(void)
{
  /* Outputs for Atomic SubSystem: '<Root>/RE_Algorithm_Run' */
  /* Switch: '<S2>/Sw_Is_suppress' incorporates:
   *  Constant: '<S2>/BSD_CLEAR2'
   *  Constant: '<S3>/BSD_CLEAR1'
   *  Constant: '<S4>/Constant'
   *  Constant: '<S5>/Constant'
   *  Constant: '<S6>/Constant'
   *  Constant: '<S9>/Constant'
   *  Inport generated from: '<Root>/Distance_L'
   *  Inport generated from: '<Root>/Bus Element In2'
   *  Inport generated from: '<Root>/Bus Element In10'
   *  Inport generated from: '<Root>/Vehicle_Speed'
   *  Logic: '<S2>/In_zone_L'
   *  Logic: '<S2>/Is_suppress'
   *  RelationalOperator: '<S4>/Compare'
   *  RelationalOperator: '<S5>/Compare'
   *  RelationalOperator: '<S6>/Compare'
   *  RelationalOperator: '<S9>/Compare'
   *  Switch: '<S2>/Sw_B_In_zone_L'
   *  Switch: '<S3>/Sw_Is_suppress'
   *  UnitDelay: '<S2>/Unit Delay'
   *  UnitDelay: '<S3>/Unit Delay'
   */
  if ((Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_Vehicle_Speed() >= 100.0F) ||
      (Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_Speed_Status() ==
       SIGNAL_FAIL)) {
    Algorithm_ARID_DEF.UnitDelay_DSTATE = BSD_CLEAR;
    Algorithm_ARID_DEF.UnitDelay_DSTATE_n = BSD_CLEAR;
  } else {
    if ((Rte_IRead_RE_Algorithm_Run_RPort_RadarData_Left_Distance() < 3.0F) &&
        (Rte_IRead_RE_Algorithm_Run_RPort_RadarData_Left_Status() == RADAR_OK))
    {
      /* Switch: '<S2>/Sw_was_clear' incorporates:
       *  Constant: '<S10>/Constant'
       *  Constant: '<S7>/Constant'
       *  Constant: '<S8>/Constant'
       *  Inport generated from: '<Root>/Bus Element In8'
       *  Inport generated from: '<Root>/Bus Element In7'
       *  Logic: '<S2>/turn_active_L'
       *  RelationalOperator: '<S10>/Compare'
       *  RelationalOperator: '<S7>/Compare'
       *  RelationalOperator: '<S8>/Compare'
       *  Switch: '<S2>/Sw_B_In_zone_L'
       *  Switch: '<S2>/Swi_turn_active_L'
       *  UnitDelay: '<S2>/Unit Delay'
       */
      if (Algorithm_ARID_DEF.UnitDelay_DSTATE == BSD_CLEAR) {
        /* Switch: '<S2>/Sw_B_In_zone_L' incorporates:
         *  Constant: '<S2>/BSD_WARNING1'
         *  Switch: '<S2>/Sw_was_clear'
         */
        Algorithm_ARID_DEF.UnitDelay_DSTATE = BSD_WARNING;
      } else if ((Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_TurnSignal() ==
                  TURN_LEFT) &&
                 (Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_TurnSignal_Status
                  () == SIGNAL_OK)) {
        /* Switch: '<S2>/Swi_turn_active_L' incorporates:
         *  Constant: '<S2>/SD_ALERT'
         *  Switch: '<S2>/Sw_B_In_zone_L'
         *  Switch: '<S2>/Sw_was_clear'
         */
        Algorithm_ARID_DEF.UnitDelay_DSTATE = BSD_ALERT;
      } else {
        /* Switch: '<S2>/Sw_B_In_zone_L' incorporates:
         *  Constant: '<S2>/BSD_WARNING'
         *  Switch: '<S2>/Sw_was_clear'
         *  Switch: '<S2>/Swi_turn_active_L'
         */
        Algorithm_ARID_DEF.UnitDelay_DSTATE = BSD_WARNING;
      }

      /* End of Switch: '<S2>/Sw_was_clear' */
    } else {
      /* Switch: '<S2>/Sw_B_In_zone_L' incorporates:
       *  Constant: '<S2>/BSD_CLEAR1'
       */
      Algorithm_ARID_DEF.UnitDelay_DSTATE = BSD_CLEAR;
    }

    /* Switch: '<S3>/Sw_B_In_zone_R' incorporates:
     *  Constant: '<S11>/Constant'
     *  Constant: '<S16>/Constant'
     *  Inport generated from: '<Root>/Distance_R'
     *  Inport generated from: '<Root>/Bus Element In1'
     *  Logic: '<S3>/In_zone_R'
     *  RelationalOperator: '<S11>/Compare'
     *  RelationalOperator: '<S16>/Compare'
     */
    if ((Rte_IRead_RE_Algorithm_Run_RPort_RadarData_Right_Distance() < 3.0F) &&
        (Rte_IRead_RE_Algorithm_Run_RPort_RadarData_Right_Status() == RADAR_OK))
    {
      /* Switch: '<S3>/Sw_was_clear' incorporates:
       *  Constant: '<S14>/Constant'
       *  Constant: '<S15>/Constant'
       *  Constant: '<S17>/Constant'
       *  Inport generated from: '<Root>/Bus Element In8'
       *  Inport generated from: '<Root>/Bus Element In7'
       *  Logic: '<S3>/turn_active_R'
       *  RelationalOperator: '<S14>/Compare'
       *  RelationalOperator: '<S15>/Compare'
       *  RelationalOperator: '<S17>/Compare'
       *  Switch: '<S3>/Swi_turn_active_R'
       *  UnitDelay: '<S3>/Unit Delay'
       */
      if (Algorithm_ARID_DEF.UnitDelay_DSTATE_n == BSD_CLEAR) {
        /* Switch: '<S3>/Sw_B_In_zone_R' incorporates:
         *  Constant: '<S3>/BSD_WARNING1'
         *  Switch: '<S3>/Sw_was_clear'
         */
        Algorithm_ARID_DEF.UnitDelay_DSTATE_n = BSD_WARNING;
      } else if ((Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_TurnSignal() ==
                  TURN_RIGHT) &&
                 (Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_TurnSignal_Status
                  () == SIGNAL_OK)) {
        /* Switch: '<S3>/Swi_turn_active_R' incorporates:
         *  Constant: '<S3>/SD_ALERT'
         *  Switch: '<S3>/Sw_B_In_zone_R'
         *  Switch: '<S3>/Sw_was_clear'
         */
        Algorithm_ARID_DEF.UnitDelay_DSTATE_n = BSD_ALERT;
      } else {
        /* Switch: '<S3>/Sw_B_In_zone_R' incorporates:
         *  Constant: '<S3>/BSD_WARNING'
         *  Switch: '<S3>/Sw_was_clear'
         *  Switch: '<S3>/Swi_turn_active_R'
         */
        Algorithm_ARID_DEF.UnitDelay_DSTATE_n = BSD_WARNING;
      }

      /* End of Switch: '<S3>/Sw_was_clear' */
    } else {
      /* Switch: '<S3>/Sw_B_In_zone_R' incorporates:
       *  Constant: '<S3>/BSD_CLEAR2'
       */
      Algorithm_ARID_DEF.UnitDelay_DSTATE_n = BSD_CLEAR;
    }

    /* End of Switch: '<S3>/Sw_B_In_zone_R' */
  }

  /* End of Switch: '<S2>/Sw_Is_suppress' */
  /* End of Outputs for SubSystem: '<Root>/RE_Algorithm_Run' */

  /* Outport generated from: '<Root>/Bus Element Out2' incorporates:
   *  UnitDelay: '<S3>/Unit Delay'
   */
  Rte_IWrite_RE_Algorithm_Run_PPort_AlgorithmState_BSD_State_Right
    (Algorithm_ARID_DEF.UnitDelay_DSTATE_n);

  /* Outport generated from: '<Root>/Bus Element Out3' incorporates:
   *  UnitDelay: '<S2>/Unit Delay'
   */
  Rte_IWrite_RE_Algorithm_Run_PPort_AlgorithmState_BSD_State_Left
    (Algorithm_ARID_DEF.UnitDelay_DSTATE);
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
