#include "Rte_Diagnostic.h"

/* Test stimulus inputs */
RadarStatus_T  stub_radar_l_st = RADAR_OK;
RadarStatus_T  stub_radar_r_st = RADAR_OK;
SignalStatus_T stub_speed_st   = SIGNAL_OK;
SignalStatus_T stub_turn_st    = SIGNAL_OK;
SignalStatus_T stub_gear_st    = SIGNAL_OK;
SignalStatus_T stub_steer_st   = SIGNAL_OK;

/* Captured outputs */
DiagEventStatus_T out_radar_l_evt = DIAG_EVT_PASSED;
DiagEventStatus_T out_radar_r_evt = DIAG_EVT_PASSED;
DiagEventStatus_T out_speed_evt   = DIAG_EVT_PASSED;
DiagEventStatus_T out_turn_evt    = DIAG_EVT_PASSED;
DiagEventStatus_T out_gear_evt    = DIAG_EVT_PASSED;
DiagEventStatus_T out_steer_evt   = DIAG_EVT_PASSED;

/* Rte_IRead stubs */
RadarStatus_T  Rte_IRead_RE_Diagnostic_Run_RPort_RadarDataLeft_Status(void)       { return stub_radar_l_st; }
RadarStatus_T  Rte_IRead_RE_Diagnostic_Run_RPort_RadarData_Right_Status(void)     { return stub_radar_r_st; }
SignalStatus_T Rte_IRead_RE_Diagnostic_Run_RPort_VehicleData_Speed_Status(void)   { return stub_speed_st; }
SignalStatus_T Rte_IRead_RE_Diagnostic_Run_RPort_VehicleData_TurnSignal_Status(void) { return stub_turn_st; }
SignalStatus_T Rte_IRead_RE_Diagnostic_Run_RPort_VehicleData_Gear_Status(void)    { return stub_gear_st; }
SignalStatus_T Rte_IRead_RE_Diagnostic_Run_RPort_VehicleData_Steering_Status(void){ return stub_steer_st; }

/* Rte_IWrite stubs */
void Rte_IWrite_RE_Diagnostic_Run_PPort_DiagStatus_Radar_Left_Event(DiagEventStatus_T u)  { out_radar_l_evt = u; }
void Rte_IWrite_RE_Diagnostic_Run_PPort_DiagStatus_Radar_Right_Event(DiagEventStatus_T u) { out_radar_r_evt = u; }
void Rte_IWrite_RE_Diagnostic_Run_PPort_DiagStatus_Speed_Event(DiagEventStatus_T u)       { out_speed_evt   = u; }
void Rte_IWrite_RE_Diagnostic_Run_PPort_DiagStatus_TurnSignal_Event(DiagEventStatus_T u)  { out_turn_evt    = u; }
void Rte_IWrite_RE_Diagnostic_Run_PPort_DiagStatus_Gear_Event(DiagEventStatus_T u)        { out_gear_evt    = u; }
void Rte_IWrite_RE_Diagnostic_Run_PPort_DiagStatus_Steering_Event(DiagEventStatus_T u)    { out_steer_evt   = u; }
