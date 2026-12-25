/* Copyright 2023 The MathWorks, Inc. */

/*
 * File: Platform_Types.h
 *
 * Definitions for AUTOSAR platform types
 *
 * This file contains stub implementations of the AUTOSAR Platform Types.
 * The stub implementations can be used for testing the generated code in
 * Simulink, for example, in SIL/PIL simulations of the component under
 * test. Note that this file should be replaced with an appropriate RTE
 * file when deploying the generated code outside of Simulink.
 */

#ifndef PLATFORM_TYPES_H
#define PLATFORM_TYPES_H

#include <stdbool.h>
#include <stdint.h>

/* Define AUTOSAR platform types */
typedef bool boolean;
typedef int16_t sint16;
typedef int32_t sint32;
typedef int8_t sint8;
typedef uint16_t uint16;
typedef uint32_t uint32;
typedef uint8_t uint8;
typedef int64_t sint64;
typedef uint64_t uint64;
typedef float float32;
typedef double float64;

#ifndef TRUE
#define TRUE 1
#endif

#ifndef FALSE
#define FALSE 0
#endif


#endif /* PLATFORM_TYPES_H */
