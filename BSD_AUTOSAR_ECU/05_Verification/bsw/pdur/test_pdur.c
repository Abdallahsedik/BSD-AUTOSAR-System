#include <stddef.h>
#include "unity_shim.h"
#include "PduR.h"
#include "pdur_stubs.h"

void setUp(void)
{
    PduR_Stubs_Reset();
    PduR_Init();
}

void tearDown(void) {}

/* PDUR-TC-01: Rx happy path forwards exact PDU ID, pointer, and DLC to Com */
static void test_pdur_tc01_rx_forwards_exact_args(void)
{
    uint8 payload[8] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88};
    PduR_CanIfRxIndication(0x03U, payload, 8U);

    TEST_ASSERT_EQUAL_INT(1, g_com_rx_spy.call_count);
    TEST_ASSERT_EQUAL_UINT8(0x03U, g_com_rx_spy.last_pdu_id);
    TEST_ASSERT_EQUAL_PTR(payload, g_com_rx_spy.last_data);
    TEST_ASSERT_EQUAL_UINT8(8U, g_com_rx_spy.last_dlc);
}

/* PDUR-TC-02: Rx valid boundary DLC = 0 is forwarded cleanly */
static void test_pdur_tc02_rx_dlc_zero_forwarded(void)
{
    uint8 payload[1] = {0x00};
    PduR_CanIfRxIndication(0x01U, payload, 0U);

    TEST_ASSERT_EQUAL_INT(1, g_com_rx_spy.call_count);
    TEST_ASSERT_EQUAL_UINT8(0U, g_com_rx_spy.last_dlc);
}

/* PDUR-TC-03: Tx happy path forwards request and returns E_OK */
static void test_pdur_tc03_tx_forwards_and_returns_e_ok(void)
{
    uint8 payload[2] = {0xAA, 0x55};
    PduInfoType pdu = { payload, 2U };
    g_canif_tx_spy.return_value = E_OK;

    Std_ReturnType ret = PduR_ComTransmit(0x02U, &pdu);

    TEST_ASSERT_EQUAL_UINT8(E_OK, ret);
    TEST_ASSERT_EQUAL_INT(1, g_canif_tx_spy.call_count);
    TEST_ASSERT_EQUAL_UINT8(0x02U, g_canif_tx_spy.last_pdu_id);
    TEST_ASSERT_EQUAL_PTR(&pdu, g_canif_tx_spy.last_pdu_info);
}

/* PDUR-TC-04: Tx error propagation returns E_NOT_OK when CanIf_Transmit fails */
static void test_pdur_tc04_tx_propagates_e_not_ok(void)
{
    uint8 payload[2] = {0x01, 0x02};
    PduInfoType pdu = { payload, 2U };
    g_canif_tx_spy.return_value = E_NOT_OK;

    Std_ReturnType ret = PduR_ComTransmit(0x02U, &pdu);

    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, ret);
    TEST_ASSERT_EQUAL_INT(1, g_canif_tx_spy.call_count);
}

/* PDUR-TC-05: Rx NULL Data pointer must NOT be forwarded to Com (TDD RED) */
static void test_pdur_tc05_rx_null_data_rejected(void)
{
    PduR_CanIfRxIndication(0x01U, NULL, 8U);

    TEST_ASSERT_EQUAL_INT(0, g_com_rx_spy.call_count);
}

/* PDUR-TC-06: Rx DLC > 8 (invalid Standard CAN 2.0 length) must NOT be forwarded (TDD RED) */
static void test_pdur_tc06_rx_dlc_over_8_rejected(void)
{
    uint8 payload[8] = {0};
    PduR_CanIfRxIndication(0x01U, payload, 9U);

    TEST_ASSERT_EQUAL_INT(0, g_com_rx_spy.call_count);
}

/* PDUR-TC-07: Tx NULL PduInfoPtr must return E_NOT_OK without calling CanIf (TDD RED) */
static void test_pdur_tc07_tx_null_pdu_info_rejected(void)
{
    Std_ReturnType ret = PduR_ComTransmit(0x01U, NULL);

    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, ret);
    TEST_ASSERT_EQUAL_INT(0, g_canif_tx_spy.call_count);
}

/* PDUR-TC-08: Tx SduDataPtr == NULL must return E_NOT_OK without calling CanIf (TDD RED) */
static void test_pdur_tc08_tx_null_sdu_data_rejected(void)
{
    PduInfoType pdu = { NULL, 2U };
    Std_ReturnType ret = PduR_ComTransmit(0x01U, &pdu);

    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, ret);
    TEST_ASSERT_EQUAL_INT(0, g_canif_tx_spy.call_count);
}

/* PDUR-TC-09: Tx SduLength > 8 must return E_NOT_OK without calling CanIf (TDD RED) */
static void test_pdur_tc09_tx_dlc_over_8_rejected(void)
{
    uint8 payload[8] = {0};
    PduInfoType pdu = { payload, 9U };
    Std_ReturnType ret = PduR_ComTransmit(0x01U, &pdu);

    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, ret);
    TEST_ASSERT_EQUAL_INT(0, g_canif_tx_spy.call_count);
}

/* PDUR-TC-10: Tx valid boundary SduLength = 8 is forwarded cleanly */
static void test_pdur_tc10_tx_dlc_8_forwarded(void)
{
    uint8 payload[8] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
    PduInfoType pdu = { payload, 8U };
    g_canif_tx_spy.return_value = E_OK;

    Std_ReturnType ret = PduR_ComTransmit(0x00U, &pdu);

    TEST_ASSERT_EQUAL_UINT8(E_OK, ret);
    TEST_ASSERT_EQUAL_INT(1, g_canif_tx_spy.call_count);
    TEST_ASSERT_EQUAL_PTR(&pdu, g_canif_tx_spy.last_pdu_info);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_pdur_tc01_rx_forwards_exact_args);
    RUN_TEST(test_pdur_tc02_rx_dlc_zero_forwarded);
    RUN_TEST(test_pdur_tc03_tx_forwards_and_returns_e_ok);
    RUN_TEST(test_pdur_tc04_tx_propagates_e_not_ok);
    RUN_TEST(test_pdur_tc05_rx_null_data_rejected);
    RUN_TEST(test_pdur_tc06_rx_dlc_over_8_rejected);
    RUN_TEST(test_pdur_tc07_tx_null_pdu_info_rejected);
    RUN_TEST(test_pdur_tc08_tx_null_sdu_data_rejected);
    RUN_TEST(test_pdur_tc09_tx_dlc_over_8_rejected);
    RUN_TEST(test_pdur_tc10_tx_dlc_8_forwarded);
    return UNITY_END();
}
