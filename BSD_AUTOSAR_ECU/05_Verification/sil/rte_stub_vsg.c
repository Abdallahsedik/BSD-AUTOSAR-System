#include "Rte_VehicleSignals.h"

/* Test stimulus inputs */
uint16 stub_speed_raw = 0;
sint16 stub_steer_raw = 0;
uint8  stub_turn_raw  = 0;
uint8  stub_gear_raw  = 0;

/* Captured outputs */
float32        out_speed         = 0.0f;
SignalStatus_T out_speed_status  = SIGNAL_FAIL;
float32        out_steer         = 0.0f;
SignalStatus_T out_steer_status  = SIGNAL_FAIL;
TurnSignal_T   out_turn          = TURN_OFF;
SignalStatus_T out_turn_status   = SIGNAL_FAIL;
Gear_T         out_gear          = GEAR_PARK;
SignalStatus_T out_gear_status   = SIGNAL_FAIL;

/* Rte_IRead stubs */
uint16 Rte_IRead_RE_VehicleSignals_Run_RPort_Vehicle_Speed_Raw_Vehicle_Speed_Raw(void) { return stub_speed_raw; }
sint16 Rte_IRead_RE_VehicleSignals_Run_RPort_Steering_Raw_Raw_steering(void)           { return stub_steer_raw; }
uint8  Rte_IRead_RE_VehicleSignals_Run_RPort_TurnSignal_Raw_Raw_turn_sig(void)         { return stub_turn_raw;  }
uint8  Rte_IRead_RE_VehicleSignals_Run_RPort_Gear_Raw_Gear_Raw(void)                   { return stub_gear_raw;  }

/* Rte_IWrite stubs */
void Rte_IWrite_RE_VehicleSignals_Run_PPort_VehicleData_Vehicle_Speed(float32 u)            { out_speed = u; }
void Rte_IWrite_RE_VehicleSignals_Run_PPort_VehicleData_Speed_Status(SignalStatus_T u)      { out_speed_status = u; }
void Rte_IWrite_RE_VehicleSignals_Run_PPort_VehicleData_Steering_Angle(float32 u)           { out_steer = u; }
void Rte_IWrite_RE_VehicleSignals_Run_PPort_VehicleData_Steering_Status(SignalStatus_T u)   { out_steer_status = u; }
void Rte_IWrite_RE_VehicleSignals_Run_PPort_VehicleData_TurnSignal(TurnSignal_T u)          { out_turn = u; }
void Rte_IWrite_RE_VehicleSignals_Run_PPort_VehicleData_TurnSignal_Status(SignalStatus_T u) { out_turn_status = u; }
void Rte_IWrite_RE_VehicleSignals_Run_PPort_VehicleData_Gear(Gear_T u)                      { out_gear = u; }
void Rte_IWrite_RE_VehicleSignals_Run_PPort_VehicleData_Gear_Status(SignalStatus_T u)       { out_gear_status = u; }