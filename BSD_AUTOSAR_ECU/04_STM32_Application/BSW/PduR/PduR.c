#include "PduR.h"
#include "../canif/CanIf.h"
#include "../Com/Com.h"

#define PDUR_CAN_MAX_DLC  (8U)

void PduR_Init(void) {}

/* CanIf -> PduR -> Com */
void PduR_CanIfRxIndication(PduIdType RxPduId, uint8* Data, uint8 DLC)
{
    if ((Data == NULL_PTR) || (DLC > PDUR_CAN_MAX_DLC))
    {
        return;
    }

    /* Forward the received data to the COM module */
    Com_RxIndication(RxPduId, Data, DLC);
}

/* Com -> PduR -> CanIf */
Std_ReturnType PduR_ComTransmit(PduIdType TxPduId, const PduInfoType* PduInfoPtr)
{
    if ((PduInfoPtr == NULL_PTR) ||
        (PduInfoPtr->SduDataPtr == NULL_PTR) ||
        (PduInfoPtr->SduLength > PDUR_CAN_MAX_DLC))
    {
        return E_NOT_OK;
    }

    /* Forward the transmit request to CanIf */
    return CanIf_Transmit(TxPduId, PduInfoPtr);
}
