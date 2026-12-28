/*
 * rte_integration.c
 * Host-based Integration RTE for BSD AUTOSAR SIL Verification.
 * Mirrors Rte.c inter-SWC buffers directly; mocks only BSW Com.
 */

#include "Std_Types.h"
#include "com_stub_integration.h"
#include "Rte.h"

/* ========================================================================== */
/* 1. INTER-SWC GLOBAL VARIABLES (RTE Sender-Receiver Buffers)                */
/* ========================================================================== */

/* RadarInput -> Algorithm/Diagnostic */
static float32        g_RadarLeft_Distance;
static RadarStatus_T  g_RadarLeft_Status;
static float32        g_RadarRight_Distance;
static RadarStatus_T  g_RadarRight_Status;

/* VehicleSignals -> Algorithm/Diagnostic */
static float32        g_Vehicle_Speed;
static SignalStatus_T g_Speed_Status;
static float32        g_Steering_Angle;
static SignalStatus_T g_Steering_Status;
static Gear_T         g_Gear;
static SignalStatus_T g_Gear_Status;
static TurnSignal_T   g_TurnSignal;
static SignalStatus_T g_TurnSignal_Status;

/* Algorithm -> Warning */
static BSDState_T     g_BSD_State_Left;
static BSDState_T     g_BSD_State_Right;

/* Diagnostic -> DEM (Placeholders) */
static DiagEventStatus_T g_Diag_RadarLeft_Event;
static DiagEventStatus_T g_Diag_RadarRight_Event;
static DiagEventStatus_T g_Diag_Speed_Event;
static DiagEventStatus_T g_Diag_Steering_Event;
static DiagEventStatus_T g_Diag_Gear_Event;
static DiagEventStatus_T g_Diag_TurnSignal_Event;

/* ========================================================================== */
/* 2. RADARINPUT SWC IMPLEMENTATIONS                                          */
/* ========================================================================== */

Distance_Raw_T Rte_IRead_RadarInput_RE_RadarInput_Run_RPort_RadarLeft_Distance_Raw(void) {
    Distance_Raw_T val = 0U; Com_ReceiveSignal(COM_SIG_RADAR_LEFT_DIST, (void*)&val); return val;
}
Status_Raw_T Rte_IRead_RadarInput_RE_RadarInput_Run_RPort_RadarLeft_Status_Raw(void) {
    Status_Raw_T val = 0U; Com_ReceiveSignal(COM_SIG_RADAR_LEFT_STATUS, (void*)&val); return val;
}
Distance_Raw_T Rte_IRead_RadarInput_RE_RadarInput_Run_RPort_RadarRight_Distance_Raw(void) {
    Distance_Raw_T val = 0U; Com_ReceiveSignal(COM_SIG_RADAR_RIGHT_DIST, (void*)&val); return val;
}
Status_Raw_T Rte_IRead_RadarInput_RE_RadarInput_Run_RPort_RadarRight_Status_Raw(void) {
    Status_Raw_T val = 0U; Com_ReceiveSignal(COM_SIG_RADAR_RIGHT_STATUS, (void*)&val); return val;
}

void Rte_IWrite_RadarInput_RE_RadarInput_Run_PPort_RadarData_Left_Distance(Distance_m_T u) {
    g_RadarLeft_Distance = u;
}
void Rte_IWrite_RadarInput_RE_RadarInput_Run_PPort_RadarData_Left_Status(RadarStatus_T u) {
    g_RadarLeft_Status = u;
}
void Rte_IWrite_RadarInput_RE_RadarInput_Run_PPort_RadarData_Right_Distance(Distance_m_T u) {
    g_RadarRight_Distance = u;
}
void Rte_IWrite_RadarInput_RE_RadarInput_Run_PPort_RadarData_Right_Status(RadarStatus_T u) {
    g_RadarRight_Status = u;
}

/* ========================================================================== */
/* 3. VEHICLESIGNALS SWC IMPLEMENTATIONS                                      */
/* ========================================================================== */

Gear_Raw_T Rte_IRead_VehicleSignals_RE_VehicleSignals_Run_RPort_Gear_Raw_Gear_Raw(void) {
    Gear_Raw_T val = 0U; Com_ReceiveSignal(COM_SIG_GEAR, (void*)&val); return val;
}
Steering_Raw_T Rte_IRead_VehicleSignals_RE_VehicleSignals_Run_RPort_Steering_Raw_Raw_steering(void) {
    Steering_Raw_T val = 0; Com_ReceiveSignal(COM_SIG_STEERING_ANGLE, (void*)&val); return val;
}
TurnSignal_Raw_T Rte_IRead_VehicleSignals_RE_VehicleSignals_Run_RPort_TurnSignal_Raw_Raw_turn_sig(void) {
    TurnSignal_Raw_T val = 0U; Com_ReceiveSignal(COM_SIG_TURN_SIGNAL, (void*)&val); return val;
}
Speed_Raw_T Rte_IRead_VehicleSignals_RE_VehicleSignals_Run_RPort_Vehicle_Speed_Raw_Vehicle_Speed_Raw(void) {
    Speed_Raw_T val = 0U; Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, (void*)&val); return val;
}

void Rte_IWrite_VehicleSignals_RE_VehicleSignals_Run_PPort_VehicleData_Steering_Status(SignalStatus_T u) {
    g_Steering_Status = u;
}
void Rte_IWrite_VehicleSignals_RE_VehicleSignals_Run_PPort_VehicleData_Steering_Angle(Steering_Angle_T u) {
    g_Steering_Angle = u;
}
void Rte_IWrite_VehicleSignals_RE_VehicleSignals_Run_PPort_VehicleData_Gear_Status(SignalStatus_T u) {
    g_Gear_Status = u;
}
void Rte_IWrite_VehicleSignals_RE_VehicleSignals_Run_PPort_VehicleData_Gear(Gear_T u) {
    g_Gear = u;
}
void Rte_IWrite_VehicleSignals_RE_VehicleSignals_Run_PPort_VehicleData_TurnSignal_Status(SignalStatus_T u) {
    g_TurnSignal_Status = u;
}
void Rte_IWrite_VehicleSignals_RE_VehicleSignals_Run_PPort_VehicleData_TurnSignal(TurnSignal_T u) {
    g_TurnSignal = u;
}
void Rte_IWrite_VehicleSignals_RE_VehicleSignals_Run_PPort_VehicleData_Vehicle_Speed(Vehicle_Speed_T u) {
    g_Vehicle_Speed = u;
}
void Rte_IWrite_VehicleSignals_RE_VehicleSignals_Run_PPort_VehicleData_Speed_Status(SignalStatus_T u) {
    g_Speed_Status = u;
}

/* ========================================================================== */
/* 4. ALGORITHM SWC IMPLEMENTATIONS                                           */
/* ========================================================================== */

RadarStatus_T Rte_IRead_Algorithm_RE_Algorithm_Run_RPort_RadarData_Right_Status(void) {
    return g_RadarRight_Status;
}
SignalStatus_T Rte_IRead_Algorithm_RE_Algorithm_Run_RPort_VehicleData_Speed_Status(void) {
    return g_Speed_Status;
}
float32 Rte_IRead_Algorithm_RE_Algorithm_Run_RPort_RadarData_Right_Distance(void) {
    return g_RadarRight_Distance;
}
float32 Rte_IRead_Algorithm_RE_Algorithm_Run_RPort_RadarData_Left_Distance(void) {
    return g_RadarLeft_Distance;
}
RadarStatus_T Rte_IRead_Algorithm_RE_Algorithm_Run_RPort_RadarData_Left_Status(void) {
    return g_RadarLeft_Status;
}
Vehicle_Speed_T Rte_IRead_Algorithm_RE_Algorithm_Run_RPort_VehicleData_Vehicle_Speed(void) {
    return g_Vehicle_Speed;
}
TurnSignal_T Rte_IRead_Algorithm_RE_Algorithm_Run_RPort_VehicleData_TurnSignal(void) {
    return g_TurnSignal;
}
SignalStatus_T Rte_IRead_Algorithm_RE_Algorithm_Run_RPort_VehicleData_TurnSignal_Status(void) {
    return g_TurnSignal_Status;
}

void Rte_IWrite_Algorithm_RE_Algorithm_Run_PPort_AlgorithmState_BSD_State_Right(BSDState_T u) {
    g_BSD_State_Right = u;
}
void Rte_IWrite_Algorithm_RE_Algorithm_Run_PPort_AlgorithmState_BSD_State_Left(BSDState_T u) {
    g_BSD_State_Left = u;
}

/* ========================================================================== */
/* 5. WARNING SWC IMPLEMENTATIONS                                             */
/* ========================================================================== */

BSDState_T Rte_IRead_Warning_RE_Warning_Run_RPort_AlgorithmState_BSD_State_Right(void) {
    return g_BSD_State_Right;
}
BSDState_T Rte_IRead_Warning_RE_Warning_Run_RPort_AlgorithmState_BSD_State_Left(void) {
    return g_BSD_State_Left;
}

void Rte_IWrite_Warning_RE_Warning_Run_PPort_WarningOutput_LED_Right(LedState_T u) {
    uint8 val = (uint8)u; Com_SendSignal(COM_SIG_LED_RIGHT, (void*)&val);
}
void Rte_IWrite_Warning_RE_Warning_Run_PPort_WarningOutput_LED_Left(LedState_T u) {
    uint8 val = (uint8)u; Com_SendSignal(COM_SIG_LED_LEFT, (void*)&val);
}
void Rte_IWrite_Warning_RE_Warning_Run_PPort_WarningOutput_Warning_State_Left(BSDState_T u) {
    uint8 val = (uint8)u; Com_SendSignal(COM_SIG_WARNING_STATE_LEFT, (void*)&val);
}
void Rte_IWrite_Warning_RE_Warning_Run_PPort_WarningOutput_Warning_State_Right(BSDState_T u) {
    uint8 val = (uint8)u; Com_SendSignal(COM_SIG_WARNING_STATE_RIGHT, (void*)&val);
}

/* ========================================================================== */
/* 6. DIAGNOSTIC SWC IMPLEMENTATIONS                                          */
/* ========================================================================== */

RadarStatus_T Rte_IRead_Diagnostic_RE_Diagnostic_Run_RPort_RadarDataLeft_Status(void) {
    return g_RadarLeft_Status;
}
SignalStatus_T Rte_IRead_Diagnostic_RE_Diagnostic_Run_RPort_VehicleData_Speed_Status(void) {
    return g_Speed_Status;
}
RadarStatus_T Rte_IRead_Diagnostic_RE_Diagnostic_Run_RPort_RadarData_Right_Status(void) {
    return g_RadarRight_Status;
}
SignalStatus_T Rte_IRead_Diagnostic_RE_Diagnostic_Run_RPort_VehicleData_Steering_Status(void) {
    return g_Steering_Status;
}
SignalStatus_T Rte_IRead_Diagnostic_RE_Diagnostic_Run_RPort_VehicleData_Gear_Status(void) {
    return g_Gear_Status;
}
SignalStatus_T Rte_IRead_Diagnostic_RE_Diagnostic_Run_RPort_VehicleData_TurnSignal_Status(void) {
    return g_TurnSignal_Status;
}

void Rte_IWrite_Diagnostic_RE_Diagnostic_Run_PPort_DiagStatus_Steering_Event(DiagEventStatus_T u) {
    g_Diag_Steering_Event = u;
}
void Rte_IWrite_Diagnostic_RE_Diagnostic_Run_PPort_DiagStatus_Radar_Left_Event(DiagEventStatus_T u) {
    g_Diag_RadarLeft_Event = u;
}
void Rte_IWrite_Diagnostic_RE_Diagnostic_Run_PPort_DiagStatus_Radar_Right_Event(DiagEventStatus_T u) {
    g_Diag_RadarRight_Event = u;
}
void Rte_IWrite_Diagnostic_RE_Diagnostic_Run_PPort_DiagStatus_Speed_Event(DiagEventStatus_T u) {
    g_Diag_Speed_Event = u;
}
void Rte_IWrite_Diagnostic_RE_Diagnostic_Run_PPort_DiagStatus_TurnSignal_Event(DiagEventStatus_T u) {
    g_Diag_TurnSignal_Event = u;
}
void Rte_IWrite_Diagnostic_RE_Diagnostic_Run_PPort_DiagStatus_Gear_Event(DiagEventStatus_T u) {
    g_Diag_Gear_Event = u;
}

/* Read-only test-bench accessor for DEM placeholders */
void RteInt_GetDiagEvents(uint8* rl, uint8* rr, uint8* spd,
                          uint8* str, uint8* gear, uint8* turn) {
    if (rl   != (uint8*)0) { *rl   = (uint8)g_Diag_RadarLeft_Event;  }
    if (rr   != (uint8*)0) { *rr   = (uint8)g_Diag_RadarRight_Event; }
    if (spd  != (uint8*)0) { *spd  = (uint8)g_Diag_Speed_Event;      }
    if (str  != (uint8*)0) { *str  = (uint8)g_Diag_Steering_Event;   }
    if (gear != (uint8*)0) { *gear = (uint8)g_Diag_Gear_Event;       }
    if (turn != (uint8*)0) { *turn = (uint8)g_Diag_TurnSignal_Event; }
}