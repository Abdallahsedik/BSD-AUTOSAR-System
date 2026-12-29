/*
 * Cortexmx_OsPorting.h
 *
 *  Created on: Sep 27, 2026
 *      Author: pc
 */

#ifndef INC_CORTEXMX_OSPORTING_H_
#define INC_CORTEXMX_OSPORTING_H_
#include "stm32f103x6.h"
#include <string.h>
#include "Std_Types.h"
#include "Systick.h"


/*
 * Target CPU core selection for portability (change this one line to port):
 *   OS_CORE_CM3 : ARM Cortex-M3 (e.g. STM32F103)
 *   OS_CORE_CM4 : ARM Cortex-M4 (optional hardware FPU context handling)
 */
#define OS_CORE_CM3   3U
#define OS_CORE_CM4   4U

#ifndef OS_TARGET_CORE
#define OS_TARGET_CORE OS_CORE_CM3
#endif

#if (OS_TARGET_CORE == OS_CORE_CM4) && defined(__VFP_FP__) && !defined(__SOFTFP__)
#define OS_HAS_FPU    1U
#else
#define OS_HAS_FPU    0U
#endif

extern int _estack ;
extern int  _end  ;/*_end == _eheap*/
#define RESERVED_HEAP_STACK   (0x200U + 0x400U)   // _Min_Heap_Size + _Min_Stack_Size


#define MainStackSize 	3072U

/* PRIMASK save/restore critical section macros (safe for nested calls) */
static inline uint32 OS_EnterCritical(void)
{
	uint32 primask;
	__asm volatile("mrs %0, primask \n\t"
	               "cpsid i         \n\t"
	               : "=r"(primask)
	               :
	               : "memory");
	return primask;
}

static inline void OS_ExitCritical(uint32 primask)
{
	__asm volatile("msr primask, %0 \n\t"
	               :
	               : "r"(primask)
	               : "memory");
}

#define OS_SET_PSP(add)       __asm volatile("msr psp, %0 \n\t" :: "r"(add) : "memory")
#define OS_GET_PSP(add)       __asm volatile("mrs %0, psp \n\t" : "=r"(add) :: "memory")

#define OS_SWITCH_SP_TO_PSP   __asm volatile("mrs r0, control \n\t" \
                                             "orr r0, r0, #0x02 \n\t" \
                                             "msr control, r0 \n\t" \
                                             "isb \n\t" ::: "r0", "memory")

#define OS_SWITCH_SP_TO_MSP   __asm volatile("mrs r0, control \n\t" \
                                             "bic r0, r0, #0x02 \n\t" \
                                             "msr control, r0 \n\t" \
                                             "isb \n\t" ::: "r0", "memory")

/* clear bit 0 in control register */
#define OS_SWITCH_TO_PRIVILEGED   __asm volatile("mrs r3, control \n\t" \
                                                 "bic r3, r3, #0x01 \n\t" \
                                                 "msr control, r3 \n\t" \
                                                 "isb \n\t" ::: "r3", "memory")

/* set bit 0 in control register */
#define OS_SWITCH_TO_UNPRIVILEGED __asm volatile("mrs r3, control \n\t" \
                                                 "orr r3, r3, #0x01 \n\t" \
                                                 "msr control, r3 \n\t" \
                                                 "isb \n\t" ::: "r3", "memory")

void OS_LaunchFirstTask(uint32 *first_psp, uint32 msp_top);
void trigger_OS_PendSV(void);
void HW_Init(void);
void Start_Ticker(void);
void Stop_Ticker(void);

/* Cortex-M exception handler prototypes (MISRA Rule 8.4 / -Wmissing-prototypes) */
void HardFault_Handler(void);
void MemManage_Handler(void);
void BusFault_Handler(void);
void UsageFault_Handler(void);
void SysTick_Handler(void);
void SVC_Handler(void);
void PendSV_Handler(void);

#endif /* INC_CORTEXMX_OSPORTING_H_ */
