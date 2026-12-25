#include "Rte_Warning.h"

/* Test stimulus inputs */
BSDState_T stub_state_left  = BSD_CLEAR;
BSDState_T stub_state_right = BSD_CLEAR;

/* Captured outputs */
LedState_T out_led_left    = LED_OFF;
LedState_T out_led_right   = LED_OFF;
BSDState_T out_warn_left   = BSD_CLEAR;
BSDState_T out_warn_right  = BSD_CLEAR;

/* Rte_IRead stubs */
BSDState_T Rte_IRead_RE_Warning_Run_RPort_AlgorithmState_BSD_State_Left(void)  { return stub_state_left;  }
BSDState_T Rte_IRead_RE_Warning_Run_RPort_AlgorithmState_BSD_State_Right(void) { return stub_state_right; }

/* Rte_IWrite stubs */
void Rte_IWrite_RE_Warning_Run_PPort_WarningOutput_LED_Left(LedState_T u)            { out_led_left   = u; }
void Rte_IWrite_RE_Warning_Run_PPort_WarningOutput_LED_Right(LedState_T u)           { out_led_right  = u; }
void Rte_IWrite_RE_Warning_Run_PPort_WarningOutput_Warning_State_Left(BSDState_T u)  { out_warn_left  = u; }
void Rte_IWrite_RE_Warning_Run_PPort_WarningOutput_Warning_State_Right(BSDState_T u) { out_warn_right = u; }