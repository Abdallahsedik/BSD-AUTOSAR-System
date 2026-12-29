#ifndef COM_STUBS_H_
#define COM_STUBS_H_

#include "Std_Types.h"
#include "PduR_Types.h"

typedef struct {
    int            call_count;
    PduIdType      last_pdu_id;
    uint8          last_length;
    uint8          last_data[8];
    Std_ReturnType return_value;
} PduRTxSpy_T;

extern PduRTxSpy_T g_pdur_tx_spy;

void Com_Stubs_Reset(void);

#endif /* COM_STUBS_H_ */
