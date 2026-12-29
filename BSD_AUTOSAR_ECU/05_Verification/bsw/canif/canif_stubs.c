#include <stddef.h>
#include "canif_stubs.h"

CanStubSpy_T g_can_spy;
PduRRxSpy_T  g_pdur_rx_spy;

const Can_ConfigType Can_Config = {0};

void CanIf_Stubs_Reset(void)
{
    g_can_spy.init_count     = 0;
    g_can_spy.set_mode_count = 0;
    g_can_spy.last_can_mode  = CAN_CS_UNINIT;
    g_can_spy.set_mode_ret   = E_OK;
    g_can_spy.write_count    = 0;
    g_can_spy.last_hth       = 0U;
    g_can_spy.last_pdu.id    = 0U;
    g_can_spy.last_pdu.length = 0U;
    g_can_spy.last_pdu.sdu   = NULL;
    g_can_spy.last_pdu.swPduHandle = 0U;
    g_can_spy.write_ret      = E_OK;

    g_pdur_rx_spy.call_count  = 0;
    g_pdur_rx_spy.last_pdu_id = 0U;
    g_pdur_rx_spy.last_data   = NULL;
    g_pdur_rx_spy.last_dlc    = 0U;
}

void Can_Init(const Can_ConfigType* Config)
{
    (void)Config;
    g_can_spy.init_count++;
}

Std_ReturnType Can_SetControllerMode(uint8 Controller, Can_ControllerStateType Transition)
{
    (void)Controller;
    g_can_spy.set_mode_count++;
    g_can_spy.last_can_mode = Transition;
    return g_can_spy.set_mode_ret;
}

Std_ReturnType Can_Write(Can_HwHandleType Hth, const Can_PduType* PduInfo)
{
    g_can_spy.write_count++;
    g_can_spy.last_hth = Hth;
    if (PduInfo != NULL)
    {
        g_can_spy.last_pdu = *PduInfo;
    }
    return g_can_spy.write_ret;
}

void PduR_CanIfRxIndication(PduIdType RxPduId, uint8* Data, uint8 DLC)
{
    g_pdur_rx_spy.call_count++;
    g_pdur_rx_spy.last_pdu_id = RxPduId;
    g_pdur_rx_spy.last_data   = Data;
    g_pdur_rx_spy.last_dlc    = DLC;
}
