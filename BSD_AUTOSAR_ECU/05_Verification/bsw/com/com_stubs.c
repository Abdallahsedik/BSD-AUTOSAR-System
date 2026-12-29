#include <stddef.h>
#include <string.h>
#include "com_stubs.h"

PduRTxSpy_T g_pdur_tx_spy;

void Com_Stubs_Reset(void)
{
    g_pdur_tx_spy.call_count  = 0;
    g_pdur_tx_spy.last_pdu_id = 0U;
    g_pdur_tx_spy.last_length = 0U;
    memset(g_pdur_tx_spy.last_data, 0, sizeof(g_pdur_tx_spy.last_data));
    g_pdur_tx_spy.return_value = E_OK;
}

Std_ReturnType PduR_ComTransmit(PduIdType TxPduId, const PduInfoType* PduInfoPtr)
{
    g_pdur_tx_spy.call_count++;
    g_pdur_tx_spy.last_pdu_id = TxPduId;
    if (PduInfoPtr != NULL)
    {
        g_pdur_tx_spy.last_length = PduInfoPtr->SduLength;
        if (PduInfoPtr->SduDataPtr != NULL)
        {
            uint8 n = (PduInfoPtr->SduLength <= 8U) ? PduInfoPtr->SduLength : 8U;
            memcpy(g_pdur_tx_spy.last_data, PduInfoPtr->SduDataPtr, n);
        }
    }
    return g_pdur_tx_spy.return_value;
}
