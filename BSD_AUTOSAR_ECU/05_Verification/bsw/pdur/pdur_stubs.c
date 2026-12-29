#include <stddef.h>
#include "pdur_stubs.h"

ComRxSpy_T   g_com_rx_spy;
CanIfTxSpy_T g_canif_tx_spy;

void PduR_Stubs_Reset(void)
{
    g_com_rx_spy.call_count  = 0;
    g_com_rx_spy.last_pdu_id = 0U;
    g_com_rx_spy.last_data   = NULL;
    g_com_rx_spy.last_dlc    = 0U;

    g_canif_tx_spy.call_count    = 0;
    g_canif_tx_spy.last_pdu_id   = 0U;
    g_canif_tx_spy.last_pdu_info = NULL;
    g_canif_tx_spy.return_value  = E_OK;
}

/* Spy replacement for Com_RxIndication */
void Com_RxIndication(PduIdType RxPduId, uint8* Data, uint8 DLC)
{
    g_com_rx_spy.call_count++;
    g_com_rx_spy.last_pdu_id = RxPduId;
    g_com_rx_spy.last_data   = Data;
    g_com_rx_spy.last_dlc    = DLC;
}

/* Spy replacement for CanIf_Transmit */
Std_ReturnType CanIf_Transmit(PduIdType CanTxPduId, const PduInfoType* PduInfoPtr)
{
    g_canif_tx_spy.call_count++;
    g_canif_tx_spy.last_pdu_id   = CanTxPduId;
    g_canif_tx_spy.last_pdu_info = PduInfoPtr;
    return g_canif_tx_spy.return_value;
}
