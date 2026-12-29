#ifndef PDUR_STUBS_H_
#define PDUR_STUBS_H_

#include "Std_Types.h"
#include "PduR_Types.h"

/* Spy state for Com_RxIndication */
typedef struct {
    int       call_count;
    PduIdType last_pdu_id;
    uint8*    last_data;
    uint8     last_dlc;
} ComRxSpy_T;

/* Spy state for CanIf_Transmit */
typedef struct {
    int                call_count;
    PduIdType          last_pdu_id;
    const PduInfoType* last_pdu_info;
    Std_ReturnType     return_value;
} CanIfTxSpy_T;

extern ComRxSpy_T   g_com_rx_spy;
extern CanIfTxSpy_T g_canif_tx_spy;

void PduR_Stubs_Reset(void);

#endif /* PDUR_STUBS_H_ */
