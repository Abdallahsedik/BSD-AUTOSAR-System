/*
 * File: Algorithm.h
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

#ifndef Algorithm_h_
#define Algorithm_h_
#ifndef Algorithm_COMMON_INCLUDES_
#define Algorithm_COMMON_INCLUDES_
#include "Platform_Types.h"
#include "Rte_Algorithm.h"
#endif                                 /* Algorithm_COMMON_INCLUDES_ */

#include "Algorithm_types.h"
#include "Rte_Type.h"

/* PublicStructure Variables for Internal Data, for system '<Root>' */
typedef struct {
  BSDState_T UnitDelay_DSTATE;         /* '<S2>/Unit Delay' */
  BSDState_T UnitDelay_DSTATE_n;       /* '<S3>/Unit Delay' */
} ARID_DEF_Algorithm_T;

/* PublicStructure Variables for Internal Data */
extern ARID_DEF_Algorithm_T Algorithm_ARID_DEF;/* '<S2>/Unit Delay' */

/*-
 * The generated code includes comments that allow you to trace directly
 * back to the appropriate location in the model.  The basic format
 * is <system>/block_name, where system is the system number (uniquely
 * assigned by Simulink) and block_name is the name of the block.
 *
 * Use the MATLAB hilite_system command to trace the generated code back
 * to the model.  For example,
 *
 * hilite_system('<S3>')    - opens system 3
 * hilite_system('<S3>/Kp') - opens and selects block Kp which resides in S3
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'Algorithm'
 * '<S1>'   : 'Algorithm/RE_Algorithm_Run'
 * '<S2>'   : 'Algorithm/RE_Algorithm_Run/Left'
 * '<S3>'   : 'Algorithm/RE_Algorithm_Run/Right'
 * '<S4>'   : 'Algorithm/RE_Algorithm_Run/Left/Is_Radar_Ok_L'
 * '<S5>'   : 'Algorithm/RE_Algorithm_Run/Left/Is_Speed_Status_Invalid'
 * '<S6>'   : 'Algorithm/RE_Algorithm_Run/Left/Is_Speed_Too_High'
 * '<S7>'   : 'Algorithm/RE_Algorithm_Run/Left/Is_Turn_Is_Left'
 * '<S8>'   : 'Algorithm/RE_Algorithm_Run/Left/Is_Turn_St_Ok_L'
 * '<S9>'   : 'Algorithm/RE_Algorithm_Run/Left/Is_distance_Ok_L'
 * '<S10>'  : 'Algorithm/RE_Algorithm_Run/Left/was_clear'
 * '<S11>'  : 'Algorithm/RE_Algorithm_Run/Right/Is_Radar_Ok_R'
 * '<S12>'  : 'Algorithm/RE_Algorithm_Run/Right/Is_Speed_Status_Invalid'
 * '<S13>'  : 'Algorithm/RE_Algorithm_Run/Right/Is_Speed_Too_High'
 * '<S14>'  : 'Algorithm/RE_Algorithm_Run/Right/Is_Turn_Is_RIGHT'
 * '<S15>'  : 'Algorithm/RE_Algorithm_Run/Right/Is_Turn_St_Ok_R'
 * '<S16>'  : 'Algorithm/RE_Algorithm_Run/Right/Is_distance_Ok_R'
 * '<S17>'  : 'Algorithm/RE_Algorithm_Run/Right/was_clear'
 */
#endif                                 /* Algorithm_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
