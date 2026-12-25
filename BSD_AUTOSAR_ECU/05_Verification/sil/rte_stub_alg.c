#include "../../04_STM32_Application/App_layer/Rte_Type.h"
#include "Rte_Algorithm.h"

/* Test stimulus inputs */
float32        stub_dist_l  = 10.0f;
RadarStatus_T  stub_st_l    = RADAR_OK;
float32        stub_dist_r  = 10.0f;
RadarStatus_T  stub_st_r    = RADAR_OK;
float32        stub_speed   = 50.0f;
SignalStatus_T stub_spd_st  = SIGNAL_OK;
TurnSignal_T   stub_turn    = TURN_OFF;
SignalStatus_T stub_turn_st = SIGNAL_OK;

/* Captured outputs */
BSDState_T out_state_l = BSD_CLEAR;
BSDState_T out_state_r = BSD_CLEAR;

/* Rte_IRead stubs (includes TurnSignal stubs for full SRS-compliant Algorithm.slx) */
float32        Rte_IRead_RE_Algorithm_Run_RPort_RadarData_Left_Distance(void)     { return stub_dist_l; }
RadarStatus_T  Rte_IRead_RE_Algorithm_Run_RPort_RadarData_Left_Status(void)       { return stub_st_l; }
float32        Rte_IRead_RE_Algorithm_Run_RPort_RadarData_Right_Distance(void)    { return stub_dist_r; }
RadarStatus_T  Rte_IRead_RE_Algorithm_Run_RPort_RadarData_Right_Status(void)      { return stub_st_r; }
float32        Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_Vehicle_Speed(void)   { return stub_speed; }
SignalStatus_T Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_Speed_Status(void)    { return stub_spd_st; }
TurnSignal_T   Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_TurnSignal(void)      { return stub_turn; }
SignalStatus_T Rte_IRead_RE_Algorithm_Run_RPort_VehicleData_TurnSignal_Status(void){ return stub_turn_st; }

/* Rte_IWrite stubs */
void Rte_IWrite_RE_Algorithm_Run_PPort_AlgorithmState_BSD_State_Left(BSDState_T u)  { out_state_l = u; }
void Rte_IWrite_RE_Algorithm_Run_PPort_AlgorithmState_BSD_State_Right(BSDState_T u) { out_state_r = u; }
