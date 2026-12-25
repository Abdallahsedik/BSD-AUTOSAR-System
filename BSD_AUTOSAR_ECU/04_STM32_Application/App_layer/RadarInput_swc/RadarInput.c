/*
 * File: RadarInput.c
 *
 * Code generated for Simulink model 'RadarInput'.
 *
 * Model version                  : 1.98
 * Simulink Coder version         : 24.1 (R2024a) 19-Nov-2023
 * C/C++ source code generated on : Fri Dec 25 19:59:25 2026
 *
 * Target selection: autosar.tlc
 * Embedded hardware selection: Intel->x86-64 (Windows64)
 * Code generation objectives:
 *    1. ROM efficiency
 *    2. RAM efficiency
 *    3. Execution efficiency
 *    4. MISRA C:2012 guidelines
 *    5. Traceability
 * Validation result: Not run
 */

#include "RadarInput.h"
#include "Rte_Type.h"
#include "Platform_Types.h"

/* Static Memory for Internal Data */
uint8 RadarInput_Counter_Prev_DSTATE;  /* '<S3>/Counter_Prev' */
uint8 RadarInpu_Counter_Prev_DSTATE_e; /* '<S4>/Counter_Prev' */

/* Model step function */
void RE_RadarInput_Run(void)
{
  float32 rtb_Distance_Out;
  Distance_Raw_T tmp;
  boolean rtb_Compare_l;
  RadarStatus_T rtb_RadarStatus;

  /* Outputs for Atomic SubSystem: '<Root>/RE_RadarInput_Run' */
  /* RelationalOperator: '<S7>/Compare' incorporates:
   *  Gain: '<S3>/Distance_scaled'
   *  Inport: '<Root>/Distance_Raw_Left'
   *  RelationalOperator: '<S6>/Compare'
   *  Switch: '<S3>/switch_counter_check_2'
   */
  tmp = Rte_IRead_RE_RadarInput_Run_RPort_RadarLeft_Distance_Raw();

  /* Switch: '<S3>/switch_counter_check' incorporates:
   *  Constant: '<S3>/Constant1'
   *  Constant: '<S6>/Constant'
   *  Constant: '<S7>/Constant'
   *  Constant: '<S8>/Constant'
   *  Inport: '<Root>/Distance_Raw_Left'
   *  Inport: '<Root>/Status_Raw_Left'
   *  Logic: '<S3>/Is_sample_valid'
   *  RelationalOperator: '<S6>/Compare'
   *  RelationalOperator: '<S7>/Compare'
   *  RelationalOperator: '<S8>/Compare'
   *  Saturate: '<S3>/Saturation'
   *  UnitDelay: '<S3>/Counter_Prev'
   */
  if ((boolean)((sint32)((((boolean)((sint32)(((tmp <= 500ULL) ? ((sint32)1) :
             ((sint32)0)) & ((tmp >= 50ULL) ? ((sint32)1) : ((sint32)0))))) ?
                          ((sint32)1) : ((sint32)0)) &
                         ((Rte_IRead_RE_RadarInput_Run_RPort_RadarLeft_Status_Raw
          () == 0ULL) ? ((sint32)1) : ((sint32)0))))) {
    /* Saturate: '<S3>/Saturation' incorporates:
     *  Constant: '<S3>/Constant'
     *  Sum: '<S3>/Add'
     *  UnitDelay: '<S3>/Counter_Prev'
     */
    if ((uint8)((sint32)((sint32)RadarInput_Counter_Prev_DSTATE + 1)) <= 3ULL) {
      RadarInput_Counter_Prev_DSTATE = (uint8)((sint32)((sint32)
        RadarInput_Counter_Prev_DSTATE + 1));
    } else {
      RadarInput_Counter_Prev_DSTATE = 3U;
    }
  } else {
    RadarInput_Counter_Prev_DSTATE = 0U;
  }

  /* End of Switch: '<S3>/switch_counter_check' */

  /* Switch: '<S3>/switch_counter_check_2' incorporates:
   *  Constant: '<S5>/Constant'
   *  RelationalOperator: '<S5>/Compare'
   *  Switch: '<S3>/switch_recovered_counter_check'
   *  UnitDelay: '<S3>/Counter_Prev'
   */
  if (RadarInput_Counter_Prev_DSTATE >= 3ULL) {
    /* Switch: '<S3>/switch_counter_check_2' incorporates:
     *  Gain: '<S3>/Distance_scaled'
     */
    rtb_Distance_Out = 0.01F * (float32)tmp;

    /* Switch: '<S3>/switch_recovered_counter_check' incorporates:
     *  Constant: '<S3>/Constant6'
     */
    rtb_RadarStatus = RADAR_OK;
  } else {
    /* Switch: '<S3>/switch_counter_check_2' incorporates:
     *  Constant: '<S3>/RADAR_DIST_FAILSAFE_M'
     */
    rtb_Distance_Out = 10.0F;

    /* Switch: '<S3>/switch_recovered_counter_check' incorporates:
     *  Constant: '<S3>/Constant5'
     */
    rtb_RadarStatus = RADAR_FAIL;
  }

  /* RelationalOperator: '<S11>/Compare' incorporates:
   *  Gain: '<S4>/Distance_scaled'
   *  Inport: '<Root>/Distance_Raw_right'
   *  RelationalOperator: '<S10>/Compare'
   *  Switch: '<S4>/switch_counter_check_2'
   */
  tmp = Rte_IRead_RE_RadarInput_Run_RPort_RadarRight_Distance_Raw();

  /* Switch: '<S4>/switch_counter_check' incorporates:
   *  Constant: '<S10>/Constant'
   *  Constant: '<S11>/Constant'
   *  Constant: '<S12>/Constant'
   *  Constant: '<S4>/Constant1'
   *  Inport: '<Root>/Distance_Raw_right'
   *  Inport: '<Root>/Status_Raw_Right'
   *  Logic: '<S4>/Is_sample_valid'
   *  RelationalOperator: '<S10>/Compare'
   *  RelationalOperator: '<S11>/Compare'
   *  RelationalOperator: '<S12>/Compare'
   *  Saturate: '<S4>/Saturation'
   *  UnitDelay: '<S4>/Counter_Prev'
   */
  if ((boolean)((sint32)((((boolean)((sint32)(((tmp <= 500ULL) ? ((sint32)1) :
             ((sint32)0)) & ((tmp >= 50ULL) ? ((sint32)1) : ((sint32)0))))) ?
                          ((sint32)1) : ((sint32)0)) &
                         ((Rte_IRead_RE_RadarInput_Run_RPort_RadarRight_Status_Raw
          () == 0ULL) ? ((sint32)1) : ((sint32)0))))) {
    /* Saturate: '<S4>/Saturation' incorporates:
     *  Constant: '<S4>/Constant'
     *  Sum: '<S4>/Add'
     *  UnitDelay: '<S4>/Counter_Prev'
     */
    if ((uint8)((sint32)((sint32)RadarInpu_Counter_Prev_DSTATE_e + 1)) <= 3ULL)
    {
      RadarInpu_Counter_Prev_DSTATE_e = (uint8)((sint32)((sint32)
        RadarInpu_Counter_Prev_DSTATE_e + 1));
    } else {
      RadarInpu_Counter_Prev_DSTATE_e = 3U;
    }
  } else {
    RadarInpu_Counter_Prev_DSTATE_e = 0U;
  }

  /* End of Switch: '<S4>/switch_counter_check' */

  /* RelationalOperator: '<S9>/Compare' incorporates:
   *  Constant: '<S9>/Constant'
   *  UnitDelay: '<S4>/Counter_Prev'
   */
  rtb_Compare_l = (RadarInpu_Counter_Prev_DSTATE_e >= 3ULL);

  /* End of Outputs for SubSystem: '<Root>/RE_RadarInput_Run' */

  /* Outport: '<Root>/distance_Left' */
  Rte_IWrite_RE_RadarInput_Run_PPort_RadarData_Left_Distance((Distance_m_T)
    rtb_Distance_Out);

  /* Outport: '<Root>/Status_Left' */
  Rte_IWrite_RE_RadarInput_Run_PPort_RadarData_Left_Status(rtb_RadarStatus);

  /* Outputs for Atomic SubSystem: '<Root>/RE_RadarInput_Run' */
  /* Switch: '<S4>/switch_counter_check_2' incorporates:
   *  Constant: '<S4>/RADAR_DIST_FAILSAFE_M'
   *  Gain: '<S4>/Distance_scaled'
   */
  if (rtb_Compare_l) {
    rtb_Distance_Out = 0.01F * (float32)tmp;
  } else {
    rtb_Distance_Out = 10.0F;
  }

  /* Outport: '<Root>/distance_right' incorporates:
   *  Switch: '<S4>/switch_counter_check_2'
   */
  Rte_IWrite_RE_RadarInput_Run_PPort_RadarData_Right_Distance((Distance_m_T)
    rtb_Distance_Out);

  /* Switch: '<S4>/switch_recovered_counter_check' incorporates:
   *  Constant: '<S4>/Constant5'
   *  Constant: '<S4>/Constant6'
   */
  if (rtb_Compare_l) {
    rtb_RadarStatus = RADAR_OK;
  } else {
    rtb_RadarStatus = RADAR_FAIL;
  }

  /* Outport: '<Root>/Status_Right' incorporates:
   *  Switch: '<S4>/switch_recovered_counter_check'
   */
  Rte_IWrite_RE_RadarInput_Run_PPort_RadarData_Right_Status(rtb_RadarStatus);

  /* End of Outputs for SubSystem: '<Root>/RE_RadarInput_Run' */
}

/* Model initialize function */
void RadarInput_Init(void)
{
  /* (no initialization code required) */
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
