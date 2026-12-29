#ifndef CANIF_STUBS_H_
#define CANIF_STUBS_H_

#include "Std_Types.h"
#include "Can_GeneralTypes.h"

typedef struct {
    int                      init_count;
    int                      set_mode_count;
    Can_ControllerStateType  last_can_mode;
    Std_ReturnType           set_mode_ret;
    int                      write_count;
    Can_HwHandleType         last_hth;
    Can_PduType              last_pdu;
    Std_ReturnType           write_ret;
} CanStubSpy_T;

typedef struct {
    int       call_count;
    PduIdType last_pdu_id;
    uint8*    last_data;
    uint8     last_dlc;
} PduRRxSpy_T;

extern CanStubSpy_T g_can_spy;
extern PduRRxSpy_T  g_pdur_rx_spy;

void CanIf_Stubs_Reset(void);

#endif /* CANIF_STUBS_H_ */
