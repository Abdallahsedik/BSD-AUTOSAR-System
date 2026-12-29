#include <stddef.h>
#include "../pdur/unity_shim.h"
#include "CanIf.h"
#include "canif_stubs.h"

void setUp(void)
{
    CanIf_Stubs_Reset();
    CanIf_Init();
    (void)CanIf_SetControllerMode(0U, CANIF_CS_STARTED);
}

void tearDown(void) {}

/* CANIF-TC-01: Transmit rejected when controller is STOPPED */
static void test_canif_tc01_tx_rejected_when_stopped(void)
{
    uint8 payload[2] = {0x01, 0x02};
    PduInfoType pdu = { payload, 2U };
    (void)CanIf_SetControllerMode(0U, CANIF_CS_STOPPED);
    g_can_spy.write_count = 0;

    Std_ReturnType ret = CanIf_Transmit(CANIF_TX_PDU_WARNING, &pdu);
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, ret);
    TEST_ASSERT_EQUAL_INT(0, g_can_spy.write_count);
}

/* CANIF-TC-02: Transmit maps PDU ID 0 -> CAN ID 0x300 and returns E_OK */
static void test_canif_tc02_tx_maps_warning_pdu_to_0x300(void)
{
    uint8 payload[2] = {0x02, 0x01};
    PduInfoType pdu = { payload, 2U };

    Std_ReturnType ret = CanIf_Transmit(CANIF_TX_PDU_WARNING, &pdu);
    TEST_ASSERT_EQUAL_UINT8(E_OK, ret);
    TEST_ASSERT_EQUAL_INT(1, g_can_spy.write_count);
    TEST_ASSERT_EQUAL_INT(0x300, (int)g_can_spy.last_pdu.id);
    TEST_ASSERT_EQUAL_UINT8(2U, g_can_spy.last_pdu.length);
}

/* CANIF-TC-03: Transmit rejects invalid TxPduId and NULL PduInfoPtr */
static void test_canif_tc03_tx_rejects_invalid_id_and_null_pdu(void)
{
    uint8 payload[2] = {0};
    PduInfoType pdu = { payload, 2U };

    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, CanIf_Transmit(CANIF_TX_PDU_COUNT, &pdu));
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, CanIf_Transmit(CANIF_TX_PDU_WARNING, NULL));
    TEST_ASSERT_EQUAL_INT(0, g_can_spy.write_count);
}

/* CANIF-TC-04: Rx maps known CAN ID 0x200 -> CANIF_RX_PDU_RADAR_L */
static void test_canif_tc04_rx_maps_0x200_to_radar_left(void)
{
    uint8 payload[8] = {0};
    CanIf_RxIndication(0x200U, payload, 8U);

    TEST_ASSERT_EQUAL_INT(1, g_pdur_rx_spy.call_count);
    TEST_ASSERT_EQUAL_UINT8(CANIF_RX_PDU_RADAR_L, g_pdur_rx_spy.last_pdu_id);
}

/* CANIF-TC-05: Rx drops unknown CAN ID 0x7FF */
static void test_canif_tc05_rx_drops_unknown_can_id(void)
{
    uint8 payload[8] = {0};
    CanIf_RxIndication(0x7FFU, payload, 8U);

    TEST_ASSERT_EQUAL_INT(0, g_pdur_rx_spy.call_count);
}

/* CANIF-TC-06: Rx ignored when controller is STOPPED */
static void test_canif_tc06_rx_ignored_when_stopped(void)
{
    uint8 payload[8] = {0};
    (void)CanIf_SetControllerMode(0U, CANIF_CS_STOPPED);
    CanIf_RxIndication(0x200U, payload, 8U);

    TEST_ASSERT_EQUAL_INT(0, g_pdur_rx_spy.call_count);
}

/* CANIF-TC-07: Transmit rejects NULL SduDataPtr (TDD RED) */
static void test_canif_tc07_tx_rejects_null_sdu_data(void)
{
    PduInfoType pdu = { NULL, 2U };
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, CanIf_Transmit(CANIF_TX_PDU_WARNING, &pdu));
    TEST_ASSERT_EQUAL_INT(0, g_can_spy.write_count);
}

/* CANIF-TC-08: Transmit rejects SduLength > 8 (TDD RED) */
static void test_canif_tc08_tx_rejects_dlc_over_8(void)
{
    uint8 payload[8] = {0};
    PduInfoType pdu = { payload, 9U };
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, CanIf_Transmit(CANIF_TX_PDU_WARNING, &pdu));
    TEST_ASSERT_EQUAL_INT(0, g_can_spy.write_count);
}

/* CANIF-TC-09: Rx drops NULL Data pointer (TDD RED) */
static void test_canif_tc09_rx_drops_null_data(void)
{
    CanIf_RxIndication(0x200U, NULL, 8U);
    TEST_ASSERT_EQUAL_INT(0, g_pdur_rx_spy.call_count);
}

/* CANIF-TC-10: Rx drops DLC > 8 (TDD RED) */
static void test_canif_tc10_rx_drops_dlc_over_8(void)
{
    uint8 payload[8] = {0};
    CanIf_RxIndication(0x200U, payload, 9U);
    TEST_ASSERT_EQUAL_INT(0, g_pdur_rx_spy.call_count);
}

/* CANIF-TC-11: Transmit maps LED PDU -> 0x301 and propagates Can_Write E_NOT_OK */
static void test_canif_tc11_tx_led_0x301_and_error_propagation(void)
{
    uint8 payload[2] = {0x01, 0x00};
    PduInfoType pdu = { payload, 2U };
    g_can_spy.write_ret = E_NOT_OK;

    Std_ReturnType ret = CanIf_Transmit(CANIF_TX_PDU_LED, &pdu);
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, ret);
    TEST_ASSERT_EQUAL_INT(1, g_can_spy.write_count);
    TEST_ASSERT_EQUAL_INT(0x301, (int)g_can_spy.last_pdu.id);
}

/* CANIF-TC-12: Rx maps all remaining configured CAN IDs to exact RxPduIds */
static void test_canif_tc12_rx_maps_all_remaining_can_ids(void)
{
    uint8 payload[8] = {0};
    const uint32 can_ids[5] = { 0x201U, 0x100U, 0x3A0U, 0x2E0U, 0x1A0U };
    const uint8  pdu_ids[5] = {
        CANIF_RX_PDU_RADAR_R,
        CANIF_RX_PDU_ABS,
        CANIF_RX_PDU_BCM,
        CANIF_RX_PDU_EPS,
        CANIF_RX_PDU_TCU
    };
    uint8 i;

    for (i = 0U; i < 5U; i++)
    {
        g_pdur_rx_spy.call_count = 0;
        CanIf_RxIndication(can_ids[i], payload, 8U);
        TEST_ASSERT_EQUAL_INT(1, g_pdur_rx_spy.call_count);
        TEST_ASSERT_EQUAL_UINT8(pdu_ids[i], g_pdur_rx_spy.last_pdu_id);
    }
}

/* CANIF-TC-13: SetControllerMode rejects invalid mode value */
static void test_canif_tc13_set_mode_rejects_invalid_mode(void)
{
    int prev_calls = g_can_spy.set_mode_count;
    Std_ReturnType ret = CanIf_SetControllerMode(0U, (CanIf_ControllerModeType)0xFFU);

    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, ret);
    TEST_ASSERT_EQUAL_INT(prev_calls, g_can_spy.set_mode_count);
}

/* CANIF-TC-14: SetControllerMode propagates Can driver failure without changing mode */
static void test_canif_tc14_set_mode_propagates_driver_failure(void)
{
    uint8 payload[2] = {0x01, 0x02};
    PduInfoType pdu = { payload, 2U };

    /* Start succeeded in setUp; now fail transition to STOPPED */
    g_can_spy.set_mode_ret = E_NOT_OK;
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, CanIf_SetControllerMode(0U, CANIF_CS_STOPPED));

    /* Controller must remain STARTED */
    TEST_ASSERT_EQUAL_UINT8(E_OK, CanIf_Transmit(CANIF_TX_PDU_WARNING, &pdu));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_canif_tc01_tx_rejected_when_stopped);
    RUN_TEST(test_canif_tc02_tx_maps_warning_pdu_to_0x300);
    RUN_TEST(test_canif_tc03_tx_rejects_invalid_id_and_null_pdu);
    RUN_TEST(test_canif_tc04_rx_maps_0x200_to_radar_left);
    RUN_TEST(test_canif_tc05_rx_drops_unknown_can_id);
    RUN_TEST(test_canif_tc06_rx_ignored_when_stopped);
    RUN_TEST(test_canif_tc07_tx_rejects_null_sdu_data);
    RUN_TEST(test_canif_tc08_tx_rejects_dlc_over_8);
    RUN_TEST(test_canif_tc09_rx_drops_null_data);
    RUN_TEST(test_canif_tc10_rx_drops_dlc_over_8);
    RUN_TEST(test_canif_tc11_tx_led_0x301_and_error_propagation);
    RUN_TEST(test_canif_tc12_rx_maps_all_remaining_can_ids);
    RUN_TEST(test_canif_tc13_set_mode_rejects_invalid_mode);
    RUN_TEST(test_canif_tc14_set_mode_propagates_driver_failure);
    return UNITY_END();
}
