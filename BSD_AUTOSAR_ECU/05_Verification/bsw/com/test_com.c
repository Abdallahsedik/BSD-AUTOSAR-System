#include <stddef.h>
#include "../pdur/unity_shim.h"
#include "Com.h"
#include "com_stubs.h"

void setUp(void)
{
    Com_Stubs_Reset();
    Com_Init();
}

void tearDown(void) {}

/* COM-TC-01: Pack 8-bit TX signals independently into 0x300 */
static void test_com_tc01_send_8bit_tx_signals(void)
{
    uint8 left = 2U;
    uint8 right = 1U;

    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_SendSignal(COM_SIG_WARNING_STATE_LEFT, &left));
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_SendSignal(COM_SIG_WARNING_STATE_RIGHT, &right));
    TEST_ASSERT_EQUAL_INT(2, g_pdur_tx_spy.call_count);
    TEST_ASSERT_EQUAL_UINT8(COM_IPDU_TX_WARNING, g_pdur_tx_spy.last_pdu_id);
    TEST_ASSERT_EQUAL_UINT8(2U, g_pdur_tx_spy.last_length);
    TEST_ASSERT_EQUAL_UINT8(2U, g_pdur_tx_spy.last_data[0]);
    TEST_ASSERT_EQUAL_UINT8(1U, g_pdur_tx_spy.last_data[1]);
}

/* COM-TC-02: Unpack 16-bit little-endian RX signal (Vehicle Speed) */
static void test_com_tc02_receive_16bit_le_speed(void)
{
    uint8 frame[8] = {0x88, 0x13, 0, 0, 0, 0, 0, 0}; /* 0x1388 = 5000 */
    uint16 speed = 0U;

    Com_RxIndication(COM_IPDU_RX_ABS, frame, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));
    TEST_ASSERT_EQUAL_INT(5000, (int)speed);
}

/* COM-TC-03: Unpack 8-bit RX signal (Turn Signal) */
static void test_com_tc03_receive_8bit_turn_signal(void)
{
    uint8 frame[8] = {0x02, 0, 0, 0, 0, 0, 0, 0};
    uint8 turn = 0U;

    Com_RxIndication(COM_IPDU_RX_BCM, frame, 1U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_TURN_SIGNAL, &turn));
    TEST_ASSERT_EQUAL_UINT8(2U, turn);
}

/* COM-TC-04: Reject out-of-range SignalId */
static void test_com_tc04_reject_invalid_signal_id(void)
{
    uint8 val = 0U;
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_SendSignal(COM_NUM_SIGNALS, &val));
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_NUM_SIGNALS, &val));
    TEST_ASSERT_EQUAL_INT(0, g_pdur_tx_spy.call_count);
}

/* COM-TC-05: Com_SendSignal must reject RX SignalId to prevent Tx buffer overflow (TDD RED) */
static void test_com_tc05_send_rejects_rx_signal_id(void)
{
    uint16 speed = 1234U;
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_SendSignal(COM_SIG_VEHICLE_SPEED, &speed));
    TEST_ASSERT_EQUAL_INT(0, g_pdur_tx_spy.call_count);
}

/* COM-TC-06: Com_ReceiveSignal must reject TX SignalId (TDD RED) */
static void test_com_tc06_receive_rejects_tx_signal_id(void)
{
    uint8 val = 0U;
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_WARNING_STATE_LEFT, &val));
}

/* COM-TC-07: Com_RxIndication must only copy DLC bytes (valid 3-byte RADAR_L, no overread; 2-byte rejected) */
static void test_com_tc07_rx_respects_dlc_no_overread(void)
{
    /* Frame has 0xFF in bytes 3..7; DLC=3 copies only bytes 0..2 and leaves tail untouched. */
    uint8 frame[8] = {0x34, 0x12, 0x01, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    uint16 dist = 0U;
    uint8 status = 0xAAU;

    Com_RxIndication(COM_IPDU_RX_RADAR_L, frame, 3U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_RADAR_LEFT_DIST, &dist));
    TEST_ASSERT_EQUAL_INT(0x1234, (int)dist);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_RADAR_LEFT_STATUS, &status));
    TEST_ASSERT_EQUAL_UINT8(0x01U, status);

    /* Truncated DLC=2 for RADAR_L (min 3) is rejected & invalidates PDU */
    Com_RxIndication(COM_IPDU_RX_RADAR_L, frame, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_RADAR_LEFT_STATUS, &status));
}

/* COM-TC-08: Reject NULL pointers and invalidate RX PDU on NULL / DLC > 8 */
static void test_com_tc08_reject_null_and_dlc_over_8(void)
{
    uint8 frame[8] = {0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99, 0x99};
    uint8 turn = 0xAAU;

    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_SendSignal(COM_SIG_WARNING_STATE_LEFT, NULL));
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_TURN_SIGNAL, NULL));
    TEST_ASSERT_EQUAL_INT(0, g_pdur_tx_spy.call_count);

    Com_RxIndication(COM_IPDU_RX_BCM, NULL, 1U);
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_TURN_SIGNAL, &turn));

    Com_RxIndication(COM_IPDU_RX_BCM, frame, 9U);
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_TURN_SIGNAL, &turn));
    TEST_ASSERT_EQUAL_UINT8(0xAAU, turn);
}

/* COM-TC-09: Ignore out-of-range RxPduId (>= COM_NUM_RX_PDUS) safely */
static void test_com_tc09_rx_ignores_invalid_pdu_id(void)
{
    uint8 frame[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8 turn = 0xAAU;

    Com_RxIndication(COM_NUM_RX_PDUS, frame, 8U);
    Com_RxIndication(0xFFU, frame, 8U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_TURN_SIGNAL, &turn));
    TEST_ASSERT_EQUAL_UINT8(0U, turn);
}

/* COM-TC-10: Pack LED TX signals (0x301) and propagate PduR E_NOT_OK */
static void test_com_tc10_tx_led_and_pdur_error_propagation(void)
{
    uint8 left = 1U;
    uint8 right = 0U;

    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_SendSignal(COM_SIG_LED_LEFT, &left));
    TEST_ASSERT_EQUAL_UINT8(COM_IPDU_TX_LED, g_pdur_tx_spy.last_pdu_id);
    TEST_ASSERT_EQUAL_UINT8(2U, g_pdur_tx_spy.last_length);
    TEST_ASSERT_EQUAL_UINT8(1U, g_pdur_tx_spy.last_data[0]);

    g_pdur_tx_spy.return_value = E_NOT_OK;
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_SendSignal(COM_SIG_LED_RIGHT, &right));
    TEST_ASSERT_EQUAL_UINT8(COM_IPDU_TX_LED, g_pdur_tx_spy.last_pdu_id);
}

/* COM-TC-11: 16-bit little-endian edge values (0x0000, 0x0001, 0x0100, 0xFFFF) */
static void test_com_tc11_receive_16bit_le_edge_values(void)
{
    uint8 f_min[2]  = {0x00, 0x00};
    uint8 f_lsb[2]  = {0x01, 0x00};
    uint8 f_msb[2]  = {0x00, 0x01};
    uint8 f_max[2]  = {0xFF, 0xFF};
    uint16 val = 0x1234U;

    Com_RxIndication(COM_IPDU_RX_EPS, f_min, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_STEERING_ANGLE, &val));
    TEST_ASSERT_EQUAL_INT(0x0000, (int)val);

    Com_RxIndication(COM_IPDU_RX_EPS, f_lsb, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_STEERING_ANGLE, &val));
    TEST_ASSERT_EQUAL_INT(0x0001, (int)val);

    Com_RxIndication(COM_IPDU_RX_EPS, f_msb, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_STEERING_ANGLE, &val));
    TEST_ASSERT_EQUAL_INT(0x0100, (int)val);

    Com_RxIndication(COM_IPDU_RX_EPS, f_max, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_STEERING_ANGLE, &val));
    TEST_ASSERT_EQUAL_INT(0xFFFF, (int)val);
}

/* COM-TC-12: Com_Init() clears previously populated TX and RX buffers */
static void test_com_tc12_reinit_clears_buffers(void)
{
    uint8 frame[8] = {0xAA, 0xBB, 0xCC, 0, 0, 0, 0, 0};
    uint8 warn = 2U;
    uint8 status = 0xFFU;

    Com_RxIndication(COM_IPDU_RX_RADAR_L, frame, 3U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_SendSignal(COM_SIG_WARNING_STATE_LEFT, &warn));

    Com_Init();

    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_RADAR_LEFT_STATUS, &status));
    TEST_ASSERT_EQUAL_UINT8(0U, status);

    /* Writing right warning must observe left warning byte cleared to 0 */
    warn = 1U;
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_SendSignal(COM_SIG_WARNING_STATE_RIGHT, &warn));
    TEST_ASSERT_EQUAL_UINT8(0U, g_pdur_tx_spy.last_data[0]);
    TEST_ASSERT_EQUAL_UINT8(1U, g_pdur_tx_spy.last_data[1]);
}

/* COM-TC-13: Truncated RX frame (< min PDU DLC) invalidates PDU so stale data is not E_OK */
static void test_com_tc13_short_rx_invalidates_pdu(void)
{
    uint8 full_frame[8]  = {0x11, 0x22, 0x01, 0, 0, 0, 0, 0};
    uint8 short_frame[2] = {0x44, 0x55};
    uint16 dist = 0x9999U;
    uint8 status = 0xAAU;

    Com_RxIndication(COM_IPDU_RX_RADAR_L, full_frame, 3U);
    Com_RxIndication(COM_IPDU_RX_RADAR_L, short_frame, 2U);

    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_RADAR_LEFT_DIST, &dist));
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_RADAR_LEFT_STATUS, &status));
}

/* COM-TC-14: DLC > 8 after valid frame invalidates PDU (old data no longer readable with E_OK) */
static void test_com_tc14_dlc_over_8_invalidates_prior_data(void)
{
    uint8 valid_frame[2]   = {0x88, 0x13}; /* 5000 */
    uint8 invalid_frame[8] = {0xFF, 0xFF, 0, 0, 0, 0, 0, 0};
    uint16 speed = 0U;

    Com_RxIndication(COM_IPDU_RX_ABS, valid_frame, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));
    TEST_ASSERT_EQUAL_INT(5000, (int)speed);

    Com_RxIndication(COM_IPDU_RX_ABS, invalid_frame, 9U);
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));
}

/* COM-TC-15: RX deadline timeout invalidates signal; fresh RX recovers to E_OK */
static void test_com_tc15_rx_timeout_and_recovery(void)
{
    uint8 frame[2] = {0x10, 0x27}; /* 10000 */
    uint16 speed = 0U;
    uint8 i;

    Com_RxIndication(COM_IPDU_RX_ABS, frame, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));

    /* 4 cycles (< 5): still valid */
    for (i = 0U; i < 4U; i++)
    {
        Com_MainFunctionRx();
    }
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));

    /* 5th cycle: deadline expired -> E_NOT_OK */
    Com_MainFunctionRx();
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));

    /* Fresh valid RX recovers */
    Com_RxIndication(COM_IPDU_RX_ABS, frame, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));
    TEST_ASSERT_EQUAL_INT(10000, (int)speed);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_com_tc01_send_8bit_tx_signals);
    RUN_TEST(test_com_tc02_receive_16bit_le_speed);
    RUN_TEST(test_com_tc03_receive_8bit_turn_signal);
    RUN_TEST(test_com_tc04_reject_invalid_signal_id);
    RUN_TEST(test_com_tc05_send_rejects_rx_signal_id);
    RUN_TEST(test_com_tc06_receive_rejects_tx_signal_id);
    RUN_TEST(test_com_tc07_rx_respects_dlc_no_overread);
    RUN_TEST(test_com_tc08_reject_null_and_dlc_over_8);
    RUN_TEST(test_com_tc09_rx_ignores_invalid_pdu_id);
    RUN_TEST(test_com_tc10_tx_led_and_pdur_error_propagation);
    RUN_TEST(test_com_tc11_receive_16bit_le_edge_values);
    RUN_TEST(test_com_tc12_reinit_clears_buffers);
    RUN_TEST(test_com_tc13_short_rx_invalidates_pdu);
    RUN_TEST(test_com_tc14_dlc_over_8_invalidates_prior_data);
    RUN_TEST(test_com_tc15_rx_timeout_and_recovery);
    return UNITY_END();
}
