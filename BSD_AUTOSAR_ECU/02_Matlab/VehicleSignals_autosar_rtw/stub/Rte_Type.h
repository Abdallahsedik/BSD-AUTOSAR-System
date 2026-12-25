/* This file contains stub implementations of the AUTOSAR RTE functions.
   The stub implementations can be used for testing the generated code in
   Simulink, for example, in SIL/PIL simulations of the component under
   test. Note that this file should be replaced with an appropriate RTE
   file when deploying the generated code outside of Simulink.

   This file is generated for:
   Atomic software component:  "VehicleSignals"
   ARXML schema: "R22-11"
   File generated on: "Fri Dec 25 20:35:24 2026"  */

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
typedef uint8 Gear_Raw_T;
typedef uint16 Speed_Raw_T;
typedef float32 Steering_Angle_T;
typedef sint16 Steering_Raw_T;
typedef uint8 TurnSignal_Raw_T;
typedef float32 Vehicle_Speed_T;

/* AUTOSAR Enumeration Types */
typedef sint32 Gear_T;

#ifndef GEAR_PARK
#define GEAR_PARK                      (0)
#endif

#ifndef GEAR_REVERSE
#define GEAR_REVERSE                   (1)
#endif

#ifndef GEAR_NEUTRAL
#define GEAR_NEUTRAL                   (2)
#endif

#ifndef GEAR_DRIVE
#define GEAR_DRIVE                     (3)
#endif

typedef sint32 SignalStatus_T;

#ifndef SIGNAL_OK
#define SIGNAL_OK                      (0)
#endif

#ifndef SIGNAL_FAIL
#define SIGNAL_FAIL                    (1)
#endif

typedef sint32 TurnSignal_T;

#ifndef TURN_OFF
#define TURN_OFF                       (0)
#endif

#ifndef TURN_LEFT
#define TURN_LEFT                      (1)
#endif

#ifndef TURN_RIGHT
#define TURN_RIGHT                     (2)
#endif

typedef void* Rte_Instance;

#endif
