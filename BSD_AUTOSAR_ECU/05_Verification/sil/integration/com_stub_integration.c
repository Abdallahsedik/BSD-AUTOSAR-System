#include "com_stub_integration.h"

/* Simulated CAN Rx buffers (raw values) */
static uint16 s_dist_l    = 0U;
static uint8  s_stat_l    = 0U;
static uint16 s_dist_r    = 0U;
static uint8  s_stat_r    = 0U;
static uint16 s_speed_raw = 0U;
static sint16 s_steer_raw = 0;
static uint8  s_turn_raw  = 0U;
static uint8  s_gear_raw  = 0U;

/* Simulated CAN Tx buffers (outputs written by Warning SWC) */
static uint8 s_led_l  = 0U;
static uint8 s_led_r  = 0U;
static uint8 s_warn_l = 0U;
static uint8 s_warn_r = 0U;

void ComStub_SetInputs(uint16 dist_l, uint8 stat_l,
                       uint16 dist_r, uint8 stat_r,
                       uint16 speed_raw, sint16 steer_raw,
                       uint8 turn_raw, uint8 gear_raw) {
    s_dist_l    = dist_l;
    s_stat_l    = stat_l;
    s_dist_r    = dist_r;
    s_stat_r    = stat_r;
    s_speed_raw = speed_raw;
    s_steer_raw = steer_raw;
    s_turn_raw  = turn_raw;
    s_gear_raw  = gear_raw;
}

void ComStub_GetOutputs(uint8* led_l, uint8* led_r,
                        uint8* warn_l, uint8* warn_r) {
    if (led_l  != (uint8*)0) { *led_l  = s_led_l;  }
    if (led_r  != (uint8*)0) { *led_r  = s_led_r;  }
    if (warn_l != (uint8*)0) { *warn_l = s_warn_l; }
    if (warn_r != (uint8*)0) { *warn_r = s_warn_r; }
}

uint8 Com_ReceiveSignal(Com_SignalIdType SignalId, void* SignalDataPtr) {
    if (SignalDataPtr == (void*)0) {
        return E_NOT_OK;
    }

    switch (SignalId) {
        case COM_SIG_RADAR_LEFT_DIST:    *(uint16*)SignalDataPtr = s_dist_l;    break;
        case COM_SIG_RADAR_LEFT_STATUS:  *(uint8*)SignalDataPtr  = s_stat_l;    break;
        case COM_SIG_RADAR_RIGHT_DIST:   *(uint16*)SignalDataPtr = s_dist_r;    break;
        case COM_SIG_RADAR_RIGHT_STATUS: *(uint8*)SignalDataPtr  = s_stat_r;    break;
        case COM_SIG_GEAR:               *(uint8*)SignalDataPtr  = s_gear_raw;  break;
        case COM_SIG_STEERING_ANGLE:     *(sint16*)SignalDataPtr = s_steer_raw; break;
        case COM_SIG_TURN_SIGNAL:        *(uint8*)SignalDataPtr  = s_turn_raw;  break;
        case COM_SIG_VEHICLE_SPEED:      *(uint16*)SignalDataPtr = s_speed_raw; break;
        default: return E_NOT_OK;
    }

    return E_OK;
}

uint8 Com_SendSignal(Com_SignalIdType SignalId, const void* SignalDataPtr) {
    if (SignalDataPtr == (const void*)0) {
        return E_NOT_OK;
    }

    switch (SignalId) {
        case COM_SIG_LED_LEFT:            s_led_l  = *(const uint8*)SignalDataPtr; break;
        case COM_SIG_LED_RIGHT:           s_led_r  = *(const uint8*)SignalDataPtr; break;
        case COM_SIG_WARNING_STATE_LEFT:  s_warn_l = *(const uint8*)SignalDataPtr; break;
        case COM_SIG_WARNING_STATE_RIGHT: s_warn_r = *(const uint8*)SignalDataPtr; break;
        default: return E_NOT_OK;
    }

    return E_OK;
}