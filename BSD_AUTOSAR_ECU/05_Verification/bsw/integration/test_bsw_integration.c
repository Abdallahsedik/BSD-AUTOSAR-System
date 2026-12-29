#include <stddef.h>
#include "../pdur/unity_shim.h"
#include "Com.h"
#include "PduR.h"
#include "CanIf.h"
#include "bsw_int_stubs.h"

void setUp(void)
{
    BswInt_Stubs_Reset();
    CanIf_Init();
    PduR_Init();
    Com_Init();
    (void)CanIf_SetControllerMode(0U, CANIF_CS_STARTED);
}

void tearDown(void) {}

/* BSW-INT-01: RX path CanIf (0x100) -> PduR -> Com -> Vehicle Speed */
static void test_bsw_int_01_rx_speed_end_to_end(void)
{
    uint8 frame[2] = {0x88, 0x13}; /* 0x1388 = 5000 (50.00 km/h) */
    uint16 speed = 0U;

    CanIf_RxIndication(0x100U, frame, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));
    TEST_ASSERT_EQUAL_INT(5000, (int)speed);
}

/* BSW-INT-02: RX path CanIf (0x200) -> PduR -> Com -> Radar Left distance & status */
static void test_bsw_int_02_rx_radar_left_end_to_end(void)
{
    uint8 frame[3] = {0x2C, 0x01, 0x00}; /* dist = 300 (3.00 m), status = 0 (OK) */
    uint16 dist = 0U;
    uint8 status = 0xFFU;

    CanIf_RxIndication(0x200U, frame, 3U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_RADAR_LEFT_DIST, &dist));
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_RADAR_LEFT_STATUS, &status));
    TEST_ASSERT_EQUAL_INT(300, (int)dist);
    TEST_ASSERT_EQUAL_UINT8(0U, status);
}

/* BSW-INT-03: TX path Com -> PduR -> CanIf -> Can_Write (0x300 Warning) */
static void test_bsw_int_03_tx_warning_end_to_end(void)
{
    uint8 left = 2U;  /* BSD_ALERT */
    uint8 right = 1U; /* BSD_WARNING */

    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_SendSignal(COM_SIG_WARNING_STATE_LEFT, &left));
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_SendSignal(COM_SIG_WARNING_STATE_RIGHT, &right));
    TEST_ASSERT_EQUAL_INT(2, g_int_can_spy.write_count);
    TEST_ASSERT_EQUAL_INT(0x300, (int)g_int_can_spy.last_can_id);
    TEST_ASSERT_EQUAL_UINT8(2U, g_int_can_spy.last_length);
    TEST_ASSERT_EQUAL_UINT8(2U, g_int_can_spy.last_data[0]);
    TEST_ASSERT_EQUAL_UINT8(1U, g_int_can_spy.last_data[1]);
}

/* BSW-INT-04: Controller STOPPED blocks both RX and TX across full BSW stack */
static void test_bsw_int_04_stopped_blocks_full_stack(void)
{
    uint8 frame[2] = {0x10, 0x27}; /* 10000 */
    uint16 speed = 0xFFFFU;
    uint8 warn = 1U;

    (void)CanIf_SetControllerMode(0U, CANIF_CS_STOPPED);

    CanIf_RxIndication(0x100U, frame, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));
    TEST_ASSERT_EQUAL_INT(0, (int)speed);

    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_SendSignal(COM_SIG_WARNING_STATE_LEFT, &warn));
    TEST_ASSERT_EQUAL_INT(0, g_int_can_spy.write_count);
}

/* BSW-INT-05: Truncated 0x200 frame (2 bytes) after valid 3-byte frame invalidates PDU end-to-end */
static void test_bsw_int_05_truncated_0x200_rejected_end_to_end(void)
{
    uint8 valid_frame[3]     = {0xC8, 0x00, 0x01}; /* 2.00 m, status = 1 (RADAR_FAIL) */
    uint8 truncated_frame[2] = {0x64, 0x00};       /* 1.00 m, missing status byte */
    uint16 dist = 0U;
    uint8 status = 0U;

    CanIf_RxIndication(0x200U, valid_frame, 3U);
    CanIf_RxIndication(0x200U, truncated_frame, 2U);

    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_RADAR_LEFT_DIST, &dist));
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_RADAR_LEFT_STATUS, &status));
}

/* BSW-INT-06: End-to-end RX timeout monitoring and recovery across Com_MainFunctionRx */
static void test_bsw_int_06_rx_timeout_and_recovery_end_to_end(void)
{
    uint8 frame[2] = {0x88, 0x13}; /* 5000 */
    uint16 speed = 0U;
    uint8 i;

    CanIf_RxIndication(0x100U, frame, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));
    TEST_ASSERT_EQUAL_INT(5000, (int)speed);

    for (i = 0U; i < 5U; i++)
    {
        Com_MainFunctionRx();
    }
    TEST_ASSERT_EQUAL_UINT8(E_NOT_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));

    CanIf_RxIndication(0x100U, frame, 2U);
    TEST_ASSERT_EQUAL_UINT8(E_OK, Com_ReceiveSignal(COM_SIG_VEHICLE_SPEED, &speed));
    TEST_ASSERT_EQUAL_INT(5000, (int)speed);
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_bsw_int_01_rx_speed_end_to_end);
    RUN_TEST(test_bsw_int_02_rx_radar_left_end_to_end);
    RUN_TEST(test_bsw_int_03_tx_warning_end_to_end);
    RUN_TEST(test_bsw_int_04_stopped_blocks_full_stack);
    RUN_TEST(test_bsw_int_05_truncated_0x200_rejected_end_to_end);
    RUN_TEST(test_bsw_int_06_rx_timeout_and_recovery_end_to_end);
    return UNITY_END();
}
