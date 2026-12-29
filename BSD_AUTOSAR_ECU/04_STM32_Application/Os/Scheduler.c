/*
 * Scheduler.c
 *
 *  Created on: Sep 27, 2026
 *      Author: pc
 */


#include "Scheduler.h"
#include "MyRtos_FIFO.h"
#include "OS.h"

OS_Control_t OS_Control;

FIFO_Buf_t READY_QUEUE;
Task_ref *READY_QUEUE_FIFO[MAX_TASKS];

uint8 Idle_task_LED = 0U;

volatile Task_ref* LastOverflowedTask = NULL_PTR;


void MyRtos_IDLE_Task(void)
{
	while (1)
	{
		__asm("wfe");
		Idle_task_LED ^= 1U;
	}
}


static void Os_TaskExit(void)
{
	(void)TerminateTask();
	while (1);
}

StatusType MYRTOS_Create_MainStack(void)
{
	StatusType Error_Status = E_OK;

	OS_Control._S_MSP_Task = ((uint32)&_estack);
	OS_Control._E_MSP_Task = (OS_Control._S_MSP_Task - MainStackSize);
	/* align 8 bytes space between main stack and PSP task stacks */
	OS_Control.PSP_Task_Locator = (OS_Control._E_MSP_Task - 8U) & ~7U;

	if (OS_Control._E_MSP_Task < ((uint32)(&_end) + RESERVED_HEAP_STACK))
	{
		return E_OS_STACKFAULT;
	}

	return Error_Status;
}

StatusType MyRTOS_Create_TaskStack(Task_ref* Tref)
{
	/* Task Frame
	 * ======
	 * xPSR
	 * PC (Task entry function)
	 * LR (return register -> Os_TaskExit)
	 * r12, r3, r2, r1, r0
	 * ====
	 * r11, r10, r9, r8, r7, r6, r5, r4 (saved/restored manually)
	 */

	if (Tref == NULL_PTR)
	{
		return E_OS_ID;
	}

	/* Place stack overflow guard word at bottom of task stack */
	*((uint32 *)Tref->_E_PSP_Task) = OS_STACK_CANARY;

	/* MAX_TASKS check belongs in MYRTOS_Create_task only (fixes C8) */
	Tref->Current_PSP = (uint32 *)(Tref->_S_PSP_Task & ~7U);

	Tref->Current_PSP--;
	if (Tref->Current_PSP <= (uint32*)Tref->_E_PSP_Task)
	{
		return E_OS_STACKFAULT;
	}
	*(Tref->Current_PSP) = 0x01000000U;  /* DUMMY_XPSR: T bit = 1 to avoid BusFault */

	Tref->Current_PSP--;
	if (Tref->Current_PSP <= (uint32*)Tref->_E_PSP_Task)
	{
		return E_OS_STACKFAULT;
	}
	*(Tref->Current_PSP) = (uint32)Tref->p_TaskEntry;  /* PC */

	Tref->Current_PSP--;
	if (Tref->Current_PSP <= (uint32*)Tref->_E_PSP_Task)
	{
		return E_OS_STACKFAULT;
	}
	*(Tref->Current_PSP) = (uint32)Os_TaskExit;  /* LR */

	for (int j = 0; j < 13; j++)
	{
		Tref->Current_PSP--;
		if (Tref->Current_PSP <= (uint32*)Tref->_E_PSP_Task)
		{
			return E_OS_STACKFAULT;
		}
		*(Tref->Current_PSP) = 0U;
	}

	return E_OK;
}


StatusType MYRTOS_Create_task(Task_ref *TRef)
{
	StatusType Error_Status = E_OK;
	uint32 aligned_size;

	if (TRef == NULL_PTR)
	{
		return E_OS_ID;
	}
	if (OS_Control.NoOfActiveTasks >= MAX_TASKS)
	{
		return E_OS_LIMIT;
	}

	aligned_size = (TRef->Stack_Size + 7U) & ~7U;  /* AAPCS 8-byte alignment (fixes C3) */
	TRef->Stack_Size = aligned_size;
	TRef->TimingWaiting.Blocking = Disable;
	TRef->HeldResCount = 0U;
	TRef->HeldResHead = NULL_PTR;
	TRef->EventsSet = 0U;
	TRef->EventsWait = 0U;
	TRef->Restarted = 0U;

	/* create PSP stack for the task and check bounds */
	TRef->TaskID = (TaskType)OS_Control.NoOfActiveTasks;
	TRef->_S_PSP_Task = OS_Control.PSP_Task_Locator & ~7U;
	TRef->_E_PSP_Task = (TRef->_S_PSP_Task - aligned_size);
	if (TRef->_E_PSP_Task < ((uint32)(&_end) + RESERVED_HEAP_STACK))
	{
		return E_OS_STACKFAULT;
	}
	/* keep locator 8-byte aligned */
	OS_Control.PSP_Task_Locator = (TRef->_E_PSP_Task - 8U) & ~7U;

	/* Init PSP task stack */
	Error_Status = MyRTOS_Create_TaskStack(TRef);

	if (Error_Status == E_OK)
	{
		OS_Control.OSTasks[OS_Control.NoOfActiveTasks] = TRef;
		OS_Control.NoOfActiveTasks++;
		TRef->TaskState = SUSPENDED;
	}

	return Error_Status;
}

/* Hook called on stack overflow */
void MyRTOS_StackOverflowHook(Task_ref* FaultyTask)
{
	__disable_irq();
	LastOverflowedTask = FaultyTask;
	while (1);
}

void MYRTOS_OS_SVC_Set(SVC_ID svc_id)
{
	(void)OS_SVC_Call(svc_id, 0U, 0U);
}

/*
 * Portable Cortex-M3 / Cortex-M4 SVC dispatcher:
 * Passes arg0 in r0, arg1 in r1, returns StatusType from r0 (written to Stack_Frame[0] by OS_SVC).
 */
StatusType OS_SVC_Call(SVC_ID svc_id, uint32 arg0, uint32 arg1)
{
	register uint32 r0 __asm("r0") = arg0;
	register uint32 r1 __asm("r1") = arg1;

	switch (svc_id)
	{
	case SVC_Activatetask:
		__asm volatile("svc #0x00" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_terminateTask:
		__asm volatile("svc #0x01" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_TaskWaitingTime:
		__asm volatile("svc #0x02" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_AquireMutex:
		__asm volatile("svc #0x03" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_ReleaseMutex:
		__asm volatile("svc #0x04" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_Schedule:
		__asm volatile("svc #0x05" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_StartOS:
		__asm volatile("svc #0x06" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_ShutdownOS:
		__asm volatile("svc #0x07" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_SetEvent:
		__asm volatile("svc #0x08" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_ClearEvent:
		__asm volatile("svc #0x09" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_GetEvent:
		__asm volatile("svc #0x0A" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	case SVC_WaitEvent:
		__asm volatile("svc #0x0B" : "+r"(r0) : "r"(r1) : "r2", "r3", "r12", "lr", "memory");
		break;
	default:
		r0 = (uint32)E_OS_NOFUNC;
		break;
	}

	return (StatusType)r0;
}


StatusType MYRTOS_Init(void)
{
	StatusType Error_Status = E_OK;

	OS_Control.OSmodeID = OSsuspend;
	Error_Status = MYRTOS_Create_MainStack();
	if (Error_Status != E_OK)
	{
		return Error_Status;
	}

	if (FIFO_init(&READY_QUEUE, READY_QUEUE_FIFO, MAX_TASKS) != FIFO_NO_ERROR)
	{
		__disable_irq();
		while (1);
	}

	strcpy(IDLE_Task->TaskName, "IdleTask");
	IDLE_Task->priority = 255U;
	IDLE_Task->p_TaskEntry = MyRtos_IDLE_Task;
	IDLE_Task->Stack_Size = 304U;

	Error_Status = MYRTOS_Create_task(IDLE_Task);
	return Error_Status;
}


static void bubbleSort(void)
{
	uint32 i, j, n;
	Task_ref* temp;
	n = OS_Control.NoOfActiveTasks;
	if (n < 2U)
	{
		return;
	}
	for (i = 0U; i < (n - 1U); i++)
	{
		for (j = 0U; j < (n - i - 1U); j++)
		{
			if (OS_Control.OSTasks[j]->priority > OS_Control.OSTasks[j + 1U]->priority)
			{
				temp = OS_Control.OSTasks[j];
				OS_Control.OSTasks[j] = OS_Control.OSTasks[j + 1U];
				OS_Control.OSTasks[j + 1U] = temp;
			}
		}
	}
}

void MYRTOS_Update_Sch_teble(void)
{
	Task_ref *temp = NULL_PTR;
	Task_ref *Ptask = NULL_PTR;
	uint8 TopPriority = 255U;     /* idle task = 255 */
	uint8 iterator = 0U;

	bubbleSort();
	while (FIFO_dequeue(&READY_QUEUE, &temp) != FIFO_EMPTY)
	{
		/* empty the queue */
	}

	/* 1- find the best task priority from (READY or RUNNING) */
	for (iterator = 0U; iterator < OS_Control.NoOfActiveTasks; iterator++)
	{
		Ptask = OS_Control.OSTasks[iterator];
		if (((Ptask->TaskState == READY) || (Ptask->TaskState == RUNNING)) &&
		    (Ptask->priority < TopPriority))
		{
			TopPriority = Ptask->priority;
		}
	}

	/* 2- enqueue only READY tasks with that priority */
	for (iterator = 0U; iterator < OS_Control.NoOfActiveTasks; iterator++)
	{
		Ptask = OS_Control.OSTasks[iterator];
		if ((Ptask->TaskState == READY) && (Ptask->priority == TopPriority))
		{
			(void)FIFO_enqueue(&READY_QUEUE, Ptask);
		}
	}
}


void Decide_whatNext(void)
{
	Task_ref* Cur = OS_Control.CurrentTask;
	uint8 SwitchNeeded = 0U;
	Task_ref* Pick = NULL_PTR;
	uint32 primask = OS_EnterCritical();

	/* Allow a higher-priority task to override a pending NextTask before PendSV runs */
	if (OS_Control.NextTask != NULL_PTR)
	{
		if ((READY_QUEUE.counter != 0U) &&
		    ((*READY_QUEUE.head)->priority < OS_Control.NextTask->priority))
		{
			OS_Control.NextTask->TaskState = READY;
			OS_Control.NextTask = NULL_PTR;
			MYRTOS_Update_Sch_teble();
		}
		else
		{
			OS_ExitCritical(primask);
			return;
		}
	}

	/* 1) Non-preemptive RUNNING task keeps the CPU unless it blocked/terminated */
	if ((Cur->SchedType == NON_PREEMPTIVE) && (Cur->TaskState == RUNNING))
	{
		OS_ExitCritical(primask);
		return;
	}

	/* 2) Current task is (SUSPENDED/WAITING) or a higher-priority task is waiting */
	if (Cur->TaskState != RUNNING)
	{
		SwitchNeeded = 1U;
	}
	else if ((READY_QUEUE.counter != 0U) && ((*READY_QUEUE.head)->priority < Cur->priority))
	{
		SwitchNeeded = 1U;
	}

	if ((SwitchNeeded != 0U) && (FIFO_dequeue(&READY_QUEUE, &Pick) == FIFO_NO_ERROR))
	{
		Pick->TaskState = RUNNING;
		if ((Pick != Cur) && (Cur->TaskState == RUNNING))  /* fixes C2 */
		{
			Cur->TaskState = READY;
		}
		OS_Control.NextTask = Pick;
	}

	OS_ExitCritical(primask);
}


/* ---- Internal privileged kernel service implementations (executed in Handler mode / SVC) ---- */

StatusType Os_ActivateTask_Internal(TaskType TaskID)
{
	Task_ref* Task = Os_GetTask(TaskID);

	if (Task == NULL_PTR)
	{
		return E_OS_ID;
	}

	if (Task->TaskState != SUSPENDED)
	{
		if ((Task->TaskClass == TASK_BASIC) && (Task->ActivationCount < Task->MaxActivations))
		{
			Task->ActivationCount++;   /* pending re-activation after TerminateTask */
			return E_OK;
		}
		return E_OS_LIMIT;
	}

	if (MyRTOS_Create_TaskStack(Task) != E_OK)
	{
		return E_OS_STACKFAULT;
	}

	/* OSEK rule: events of an extended task are cleared when transitioning SUSPENDED -> READY */
	if (Task->TaskClass == TASK_EXTENDED)
	{
		Task->EventsSet = 0U;
		Task->EventsWait = 0U;
	}

	Task->ActivationCount = 1U;
	Task->TaskState = READY;

	MYRTOS_Update_Sch_teble();
	if (OS_Control.OSmodeID == OsRunning)
	{
		Decide_whatNext();
		if (OS_Control.NextTask != NULL_PTR)
		{
			trigger_OS_PendSV();
		}
	}

	return E_OK;
}

StatusType Os_TerminateTask_Internal(void)
{
	Task_ref* Cur = OS_Control.CurrentTask;

	if (Cur == NULL_PTR)
	{
		return E_OS_STATE;
	}

	/* OSEK rule: may not terminate while holding a resource */
	if (Cur->HeldResCount > 0U)
	{
		return E_OS_RESOURCE;
	}

	/* Change state atomically inside SVC; preserve WAITING if already blocked */
	if (Cur->TaskState == RUNNING)
	{
		Cur->TaskState = SUSPENDED;
	}

	if (Cur->TaskState == SUSPENDED)
	{
		if (Cur->ActivationCount > 0U)
		{
			Cur->ActivationCount--;
		}

		if (Cur->ActivationCount > 0U)   /* pending activation exists */
		{
			if (MyRTOS_Create_TaskStack(Cur) != E_OK)
			{
				return E_OS_STACKFAULT;
			}
			Cur->TaskState = READY;
			Cur->Restarted = 1U;
		}
	}

	MYRTOS_Update_Sch_teble();
	if (OS_Control.OSmodeID == OsRunning)
	{
		Decide_whatNext();
		if (OS_Control.NextTask != NULL_PTR)
		{
			trigger_OS_PendSV();
		}
	}

	return E_OK;
}

StatusType Os_TaskWait_Internal(TaskType TaskID, uint32 NoTicks)
{
	Task_ref* Task = Os_GetTask(TaskID);

	if (Task == NULL_PTR)
	{
		return E_OS_ID;
	}
	if (OS_Control.OSmodeID != OsRunning)
	{
		return E_OS_CALLEVEL;
	}
	if (NoTicks == 0U)
	{
		return E_OS_VALUE;
	}
	if (Task == IDLE_Task)
	{
		return E_OS_STATE;
	}
	if (Task->TaskClass != TASK_EXTENDED)
	{
		return E_OS_ACCESS;
	}

	if (Task == OS_Control.CurrentTask)
	{
		/* OSEK rule: task may not block while holding a resource */
		if (Task->HeldResCount > 0U)
		{
			return E_OS_RESOURCE;
		}
		Task->TimingWaiting.Blocking    = Enable;
		Task->TimingWaiting.Ticks_Count = NoTicks;
		Task->TaskState = WAITING;

		MYRTOS_Update_Sch_teble();
		Decide_whatNext();
		if (OS_Control.NextTask != NULL_PTR)
		{
			trigger_OS_PendSV();
		}
		return E_OK;
	}

	/* Block another task (must currently be READY) */
	if (Task->TaskState != READY)
	{
		return E_OS_STATE;
	}
	Task->TimingWaiting.Blocking    = Enable;
	Task->TimingWaiting.Ticks_Count = NoTicks;
	Task->TaskState = WAITING;

	MYRTOS_Update_Sch_teble();
	return E_OK;
}

StatusType Os_GetResource_Internal(Resource_t* Res)
{
	Task_ref* Cur = OS_Control.CurrentTask;

	if ((Res == NULL_PTR) || (Cur == NULL_PTR))
	{
		return E_OS_ID;
	}

	/* Resource already occupied (including recursive acquisition by same task) */
	if (Res->Owner != NULL_PTR)
	{
		return E_OS_STATE;
	}

	/* Priority ceiling protocol: push onto task's LIFO resource stack atomically */
	Res->Owner            = Cur;
	Res->PreviousPriority = Cur->priority;
	Res->PrevRes          = Cur->HeldResHead;
	Cur->HeldResHead      = Res;
	Cur->HeldResCount++;

	/* Lower number = higher priority in this kernel */
	if (Cur->priority > Res->CeilingPriority)
	{
		Cur->priority = Res->CeilingPriority;
	}

	return E_OK;
}

StatusType Os_ReleaseResource_Internal(Resource_t* Res)
{
	Task_ref* Cur = OS_Control.CurrentTask;

	if ((Res == NULL_PTR) || (Cur == NULL_PTR))
	{
		return E_OS_ID;
	}
	if (Res->Owner != Cur)
	{
		return E_OS_STATE;
	}

	/* Enforce LIFO release order for nested resources */
	if (Cur->HeldResHead != Res)
	{
		return E_OS_NOFUNC;
	}

	Cur->HeldResHead = Res->PrevRes;
	Cur->HeldResCount--;
	Cur->priority = Res->PreviousPriority;
	Res->Owner = NULL_PTR;
	Res->PrevRes = NULL_PTR;

	MYRTOS_Update_Sch_teble();
	if (OS_Control.OSmodeID == OsRunning)
	{
		Decide_whatNext();
		if (OS_Control.NextTask != NULL_PTR)
		{
			trigger_OS_PendSV();
		}
	}

	return E_OK;
}

StatusType Os_Schedule_Internal(void)
{
	Task_ref* Cur = OS_Control.CurrentTask;
	SchedulingType_t Saved;

	if (Cur == NULL_PTR)
	{
		return E_OS_STATE;
	}
	if (Cur->SchedType != NON_PREEMPTIVE)
	{
		return E_OS_CALLEVEL;
	}
	if (Cur->HeldResCount > 0U)
	{
		return E_OS_RESOURCE;
	}

	MYRTOS_Update_Sch_teble();
	if (OS_Control.OSmodeID == OsRunning)
	{
		Saved = Cur->SchedType;
		Cur->SchedType = FULL_PREEMPTIVE;
		Decide_whatNext();
		Cur->SchedType = Saved;
		if (OS_Control.NextTask != NULL_PTR)
		{
			trigger_OS_PendSV();
		}
	}

	return E_OK;
}

/* ---- OSEK Event Services ---- */

StatusType Os_SetEvent_Internal(TaskType TaskID, EventMaskType Mask)
{
	Task_ref* Task = Os_GetTask(TaskID);

	if (Task == NULL_PTR)
	{
		return E_OS_ID;
	}
	if (Task->TaskClass != TASK_EXTENDED)
	{
		return E_OS_ACCESS;
	}
	if (Task->TaskState == SUSPENDED)
	{
		return E_OS_STATE;
	}

	Task->EventsSet |= Mask;

	if ((Task->TaskState == WAITING) && ((Task->EventsSet & Task->EventsWait) != 0U))
	{
		Task->EventsWait = 0U;
		Task->TimingWaiting.Blocking = Disable;
		Task->TimingWaiting.Ticks_Count = 0U;
		Task->TaskState = READY;

		MYRTOS_Update_Sch_teble();
		if (OS_Control.OSmodeID == OsRunning)
		{
			Decide_whatNext();
			if (OS_Control.NextTask != NULL_PTR)
			{
				trigger_OS_PendSV();
			}
		}
	}

	return E_OK;
}

StatusType Os_ClearEvent_Internal(EventMaskType Mask)
{
	Task_ref* Cur = OS_Control.CurrentTask;

	if (Cur == NULL_PTR)
	{
		return E_OS_STATE;
	}
	if (Cur->TaskClass != TASK_EXTENDED)
	{
		return E_OS_ACCESS;
	}

	Cur->EventsSet &= ~Mask;
	return E_OK;
}

StatusType Os_GetEvent_Internal(TaskType TaskID, EventMaskRefType Event)
{
	Task_ref* Task = Os_GetTask(TaskID);

	if ((Task == NULL_PTR) || (Event == NULL_PTR))
	{
		return E_OS_ID;
	}
	if (Task->TaskClass != TASK_EXTENDED)
	{
		return E_OS_ACCESS;
	}
	if (Task->TaskState == SUSPENDED)
	{
		return E_OS_STATE;
	}

	*Event = Task->EventsSet;
	return E_OK;
}

StatusType Os_WaitEvent_Internal(EventMaskType Mask)
{
	Task_ref* Cur = OS_Control.CurrentTask;

	if (Cur == NULL_PTR)
	{
		return E_OS_STATE;
	}
	if (Cur->TaskClass != TASK_EXTENDED)
	{
		return E_OS_ACCESS;
	}
	if (Cur->HeldResCount > 0U)
	{
		return E_OS_RESOURCE;
	}

	if ((Cur->EventsSet & Mask) == 0U)
	{
		Cur->EventsWait = Mask;
		Cur->TaskState = WAITING;

		MYRTOS_Update_Sch_teble();
		if (OS_Control.OSmodeID == OsRunning)
		{
			Decide_whatNext();
			if (OS_Control.NextTask != NULL_PTR)
			{
				trigger_OS_PendSV();
			}
		}
	}

	return E_OK;
}


/* Execute specific OS service in Handler mode (privileged).
 * Stack_Frame layout: r0, r1, r2, r3, r12, lr, pc, xpsr
 * Return StatusType is written back to Stack_Frame[0] (r0). */
void OS_SVC(uint32 *Stack_Frame)
{
	uint8 SVC_Number = 0U;
	uint32 arg0 = Stack_Frame[0];
	uint32 arg1 = Stack_Frame[1];
	StatusType ret = E_OK;

	SVC_Number = *((uint8 *)(((uint8 *)Stack_Frame[6]) - 2U));

	switch (SVC_Number)
	{
	case SVC_Activatetask:
		ret = Os_ActivateTask_Internal((TaskType)arg0);
		break;

	case SVC_terminateTask:
		ret = Os_TerminateTask_Internal();
		break;

	case SVC_TaskWaitingTime:
		ret = Os_TaskWait_Internal((TaskType)arg0, arg1);
		break;

	case SVC_AquireMutex:
		ret = Os_GetResource_Internal((Resource_t*)arg0);
		break;

	case SVC_ReleaseMutex:
		ret = Os_ReleaseResource_Internal((Resource_t*)arg0);
		break;

	case SVC_Schedule:
		ret = Os_Schedule_Internal();
		break;

	case SVC_StartOS:
		/* Exception-return directly into the first task (fixes C4) */
		OS_LaunchFirstTask(OS_Control.CurrentTask->Current_PSP, OS_Control._S_MSP_Task);
		break;

	case SVC_ShutdownOS:
		/* Privileged shutdown for unprivileged tasks (fixes C5) */
		__disable_irq();
		OS_Control.OSmodeID = OSsuspend;
		Stop_Ticker();
		while (1);
		break;

	case SVC_SetEvent:
		ret = Os_SetEvent_Internal((TaskType)arg0, (EventMaskType)arg1);
		break;

	case SVC_ClearEvent:
		ret = Os_ClearEvent_Internal((EventMaskType)arg0);
		break;

	case SVC_GetEvent:
		ret = Os_GetEvent_Internal((TaskType)arg0, (EventMaskRefType)arg1);
		break;

	case SVC_WaitEvent:
		ret = Os_WaitEvent_Internal((EventMaskType)arg0);
		break;

	default:
		ret = E_OS_NOFUNC;
		break;
	}

	Stack_Frame[0] = (uint32)ret;
}


/* C helper called from pure-assembly PendSV_Handler (fixes C1) */
__attribute__((used)) uint32 *Os_SwitchContext(uint32 *psp)
{
	Task_ref *cur = OS_Control.CurrentTask;

	if (cur->Restarted != 0U)
	{
		cur->Restarted = 0U;   /* keep fresh frame rebuilt in OS_SVC */
	}
	else
	{
		/* Check live PSP and stack canary on every context switch */
		if (((uint32)psp <= cur->_E_PSP_Task) || (*(uint32 *)cur->_E_PSP_Task != OS_STACK_CANARY))
		{
			MyRTOS_StackOverflowHook(cur);
		}
		cur->Current_PSP = psp;
	}

	if (OS_Control.NextTask != NULL_PTR)
	{
		OS_Control.CurrentTask = OS_Control.NextTask;
		OS_Control.NextTask = NULL_PTR;
	}

	return OS_Control.CurrentTask->Current_PSP;
}

/* Pure-assembly PendSV handler: portable across Cortex-M3 and Cortex-M4 (fixes C1) */
__attribute__((naked)) void PendSV_Handler(void)
{
	__asm volatile(
		"mrs   r0, psp           \n\t"
		"stmdb r0!, {r4-r11}     \n\t"
#if (OS_HAS_FPU == 1U)
		"tst   lr, #0x10         \n\t"  /* extended frame (FPU used)? */
		"it    eq                \n\t"
		"vstmdbeq r0!, {s16-s31} \n\t"
#endif
		"push  {r3, lr}          \n\t"  /* keeps MSP 8-byte aligned */
		"bl    Os_SwitchContext  \n\t"
		"pop   {r3, lr}          \n\t"
#if (OS_HAS_FPU == 1U)
		"tst   lr, #0x10         \n\t"
		"it    eq                \n\t"
		"vldmiaeq r0!, {s16-s31} \n\t"
#endif
		"ldmia r0!, {r4-r11}     \n\t"
		"msr   psp, r0           \n\t"
		"bx    lr                \n\t"
	);
}


void MYRTOS_Update_TasksWaitingTime(void)
{
	for (uint32 i = 0U; i < OS_Control.NoOfActiveTasks; i++)
	{
		if ((OS_Control.OSTasks[i]->TaskState == WAITING) &&
		    (OS_Control.OSTasks[i]->TimingWaiting.Blocking == Enable))
		{
			OS_Control.OSTasks[i]->TimingWaiting.Ticks_Count--;
			if (OS_Control.OSTasks[i]->TimingWaiting.Ticks_Count == 0U)
			{
				OS_Control.OSTasks[i]->TimingWaiting.Blocking = Disable;
				OS_Control.OSTasks[i]->TaskState = READY;
			}
		}
	}

	MYRTOS_Update_Sch_teble();

	if (OS_Control.OSmodeID == OsRunning)
	{
		Decide_whatNext();
		if (OS_Control.NextTask != NULL_PTR)
		{
			trigger_OS_PendSV();
		}
	}
}
