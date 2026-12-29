/*
 * Cortexmx_OsPorting.c
 *
 *  Created on: Sep 27, 2026
 *      Author: pc
 */


#include "Cortexmx_OsPorting.h"
#include "Scheduler.h"

uint8 Systick_LED=1;
void HardFault_Handler(void){
	while(1);

}
void	MemManage_Handler(void){
	while(1);
}
void	BusFault_Handler(void){
	while(1);
}
void UsageFault_Handler(void){
	while(1);
}

void SysTick_Handler(void)
{
	uint32 current_psp = 0U;

	Systick_LED ^= 1U;
	if ((OS_Control.OSmodeID == OsRunning) && (OS_Control.CurrentTask != NULL_PTR))
	{
		/* Read live PSP (not stale saved Current_PSP) and verify stack canary */
		OS_GET_PSP(current_psp);
		if ((current_psp <= OS_Control.CurrentTask->_E_PSP_Task) ||
		    (*(uint32 *)OS_Control.CurrentTask->_E_PSP_Task != OS_STACK_CANARY))
		{
			MyRTOS_StackOverflowHook(OS_Control.CurrentTask);
		}
	}

	/* counts waiting tasks, rebuilds the queue, decides, triggers PendSV if needed */
	MYRTOS_Update_TasksWaitingTime();
}
__attribute__ ((naked)) void SVC_Handler(void)
{
	__asm volatile ("tst lr ,#4 \n\t"
			"ITE EQ   \n\t"
			"mrseq r0 ,msp \n\t"
			"mrsne r0 ,psp \n\t"
			"B OS_SVC");


}
/*
 * Launch the very first task by exception return from SVC (Handler mode).
 * r0 = first task's initial PSP (pointing to saved r4-r11)
 * r1 = top of MSP to reclaim Start_OS's call frame
 * Portable across Cortex-M3 and Cortex-M4.
 */
__attribute__ ((naked)) void OS_LaunchFirstTask(uint32 *first_psp, uint32 msp_top)
{
	(void)first_psp;
	(void)msp_top;
	__asm volatile(
		"ldmia r0!, {r4-r11}     \n\t"
		"msr   psp, r0           \n\t"
		"msr   msp, r1           \n\t"
		"movs  r0, #0x03         \n\t"  /* CONTROL: nPRIV=1 (unprivileged), SPSEL=1 (PSP) */
		"msr   control, r0       \n\t"
		"isb                     \n\t"
		"ldr   lr, =0xFFFFFFFD   \n\t"  /* EXC_RETURN: Thread mode, PSP, basic frame */
		"bx    lr                \n\t"
	);
}

void HW_Init(void)
{
	__NVIC_SetPriority(PendSV_IRQn, 15);
	/* Keep SVC slightly higher priority than PendSV so SVC completes before context switch */
	__NVIC_SetPriority(SVCall_IRQn, 14);
}

void trigger_OS_PendSV(void)
{
	SCB->ICSR |= SCB_ICSR_PENDSVSET_Msk;
}

void Start_Ticker(void)
{
	Systick_Config(8000);
}

void Stop_Ticker(void)
{
	Systick_Stop();
}



