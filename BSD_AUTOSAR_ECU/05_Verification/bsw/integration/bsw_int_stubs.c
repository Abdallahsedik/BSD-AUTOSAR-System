#include <stddef.h>
#include <string.h>
#include "bsw_int_stubs.h"

BswIntCanSpy_T g_int_can_spy;

const Can_ConfigType Can_Config = {0};

void BswInt_Stubs_Reset(void)
{
    g_int_can_spy.init_count     = 0;
    g_int_can_spy.set_mode_count = 0;
    g_int_can_spy.last_can_mode  = CAN_CS_UNINIT;
    g_int_can_spy.set_mode_ret   = E_OK;
    g_int_can_spy.write_count    = 0;
    g_int_can_spy.last_hth       = 0U;
    g_int_can_spy.last_can_id    = 0U;
    g_int_can_spy.last_length    = 0U;
    memset(g_int_can_spy.last_data, 0, sizeof(g_int_can_spy.last_data));
    g_int_can_spy.write_ret      = E_OK;
}

void Can_Init(const Can_ConfigType* Config)
{
    (void)Config;
    g_int_can_spy.init_count++;
}

Std_ReturnType Can_SetControllerMode(uint8 Controller, Can_ControllerStateType Transition)
{
    (void)Controller;
    g_int_can_spy.set_mode_count++;
    g_int_can_spy.last_can_mode = Transition;
    return g_int_can_spy.set_mode_ret;
}

Std_ReturnType Can_Write(Can_HwHandleType Hth, const Can_PduType* PduInfo)
{
    g_int_can_spy.write_count++;
    g_int_can_spy.last_hth = Hth;
    if (PduInfo != NULL)
    {
        g_int_can_spy.last_can_id = PduInfo->id;
        g_int_can_spy.last_length = PduInfo->length;
        if (PduInfo->sdu != NULL)
        {
            uint8 n = (PduInfo->length <= 8U) ? PduInfo->length : 8U;
            memcpy(g_int_can_spy.last_data, PduInfo->sdu, n);
        }
    }
    return g_int_can_spy.write_ret;
}
