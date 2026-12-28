#ifndef COM_STUB_INTEGRATION_H_
#define COM_STUB_INTEGRATION_H_

#include "Std_Types.h"

#ifndef E_OK
#define E_OK      (0x00U)
#endif
#ifndef E_NOT_OK
#define E_NOT_OK  (0x01U)
#endif
/* Signal IDs matching Rte.c */
typedef enum {
    COM_SIG_RADAR_LEFT_DIST = 0,
    COM_SIG_RADAR_LEFT_STATUS,
    COM_SIG_RADAR_RIGHT_DIST,
    COM_SIG_RADAR_RIGHT_STATUS,
    COM_SIG_GEAR,
    COM_SIG_STEERING_ANGLE,
    COM_SIG_TURN_SIGNAL,
    COM_SIG_VEHICLE_SPEED,
    COM_SIG_LED_LEFT,
    COM_SIG_LED_RIGHT,
    COM_SIG_WARNING_STATE_LEFT,
    COM_SIG_WARNING_STATE_RIGHT
} Com_SignalIdType;

uint8 Com_ReceiveSignal(Com_SignalIdType SignalId, void* SignalDataPtr);
uint8 Com_SendSignal(Com_SignalIdType SignalId, const void* SignalDataPtr);

/* Test-bench helpers (inject raw CAN inputs & inspect outputs) */
void ComStub_SetInputs(uint16 dist_l, uint8 stat_l,
                       uint16 dist_r, uint8 stat_r,
                       uint16 speed_raw, sint16 steer_raw,
                       uint8 turn_raw, uint8 gear_raw);

void ComStub_GetOutputs(uint8* led_l, uint8* led_r,
                        uint8* warn_l, uint8* warn_r);

#endif