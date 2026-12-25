/* This file contains stub implementations of the AUTOSAR RTE functions.
   The stub implementations can be used for testing the generated code in
   Simulink, for example, in SIL/PIL simulations of the component under
   test. Note that this file should be replaced with an appropriate RTE
   file when deploying the generated code outside of Simulink.

   This file is generated for:
   Atomic software component:  "Diagnostic"
   ARXML schema: "R22-11"
   File generated on: "Fri Dec 25 20:34:49 2026"  */

#ifndef Rte_Type_h
#define Rte_Type_h
#include "Std_Types.h"

/* AUTOSAR RTE Status Types */
#ifndef RTE_E_OK
#define RTE_E_OK                       (0x00)
#endif

#ifndef RTE_E_LOST_DATA
#define RTE_E_LOST_DATA                (0x40)
#endif

#ifndef RTE_E_LIMIT
#define RTE_E_LIMIT                    (0x82)
#endif

#ifndef E2E_E_OK
#define E2E_E_OK                       (0x00)
#endif

#ifndef E2EPW_STATUS_OK
#define E2EPW_STATUS_OK                (0x00)
#endif

#ifndef E2EPW_STATUS_OKSOMELOST
#define E2EPW_STATUS_OKSOMELOST        (0x20)
#endif

/* AUTOSAR Implementation data types, specific to software component */
/* AUTOSAR Enumeration Types */
typedef sint32 DiagEventStatus_T;

#ifndef DIAG_EVT_PASSED
#define DIAG_EVT_PASSED                (0)
#endif

#ifndef DIAG_EVT_FAILED
#define DIAG_EVT_FAILED                (1)
#endif

typedef sint32 RadarStatus_T;

#ifndef RADAR_OK
#define RADAR_OK                       (0)
#endif

#ifndef RADAR_FAIL
#define RADAR_FAIL                     (1)
#endif

typedef sint32 SignalStatus_T;

#ifndef SIGNAL_OK
#define SIGNAL_OK                      (0)
#endif

#ifndef SIGNAL_FAIL
#define SIGNAL_FAIL                    (1)
#endif

typedef void* Rte_Instance;

#endif
