/*
 * OS.c
 *
 *  Created on: Oct 2, 2026
 *      Author: pc
 */

#include "OS.h"
#include "MyRtos_FIFO.h"

Task_ref TasksPool[MAX_TASKS];
extern FIFO_Buf_t READY_QUEUE;
extern Task_ref *READY_QUEUE_FIFO[];

/* internal helper: TaskType -> TCB */
Task_ref* Os_GetTask(TaskType TaskID)
{
	uint8 i;
	if (TaskID == INVALID_TASK)
	{
		return NULL_PTR;
	}
	for (i = 0U; i < OS_Control.NoOfActiveTasks; i++)
	{
		if (OS_Control.OSTasks[i]->TaskID == TaskID)
		{
			return OS_Control.OSTasks[i];   /* pointer moves, ID travels with it */
		}
	}
	return NULL_PTR;
}

StatusType ActivateTask(TaskType TaskID)
{
	/* Before Start_OS or inside an ISR (Handler mode), execute directly in privileged mode */
	if ((__get_IPSR() != 0U) || (OS_Control.OSmodeID != OsRunning))
	{
		return Os_ActivateTask_Internal(TaskID);
	}

	/* From unprivileged Thread mode, route atomically through SVC */
	return OS_SVC_Call(SVC_Activatetask, (uint32)TaskID, 0U);
}

StatusType TerminateTask(void)
{
	StatusType status;

	if (__get_IPSR() != 0U)        /* task level only, not from an ISR */
	{
		return E_OS_CALLEVEL;
	}
	if (OS_Control.CurrentTask == NULL_PTR)
	{
		return E_OS_STATE;
	}

	/* State transition, resource check, and rescheduling happen atomically inside SVC */
	status = OS_SVC_Call(SVC_terminateTask, 0U, 0U);
	if (status != E_OK)
	{
		/* e.g. E_OS_RESOURCE when task still holds a resource — return error to caller */
		return status;
	}

	/* ===== OSEK: this point is unreachable on success =====
	 * (next activation gets a fresh stack frame). If we get here,
	 * no context switch happened = kernel bug. Fail via privileged SVC: */
	ShutdownOS(E_OS_ILLEGAL);
	while (1);
}

StatusType TaskWait(TaskType TaskID, uint32 NoTicks)
{
	if (__get_IPSR() != 0U)
	{
		/* an ISR can never block — there is no task context to suspend */
		return E_OS_CALLEVEL;
	}
	if (OS_Control.OSmodeID != OsRunning)
	{
		/* services are only valid between StartOS and ShutdownOS */
		return E_OS_CALLEVEL;
	}

	return OS_SVC_Call(SVC_TaskWaitingTime, (uint32)TaskID, NoTicks);
}

StatusType Os_Delay(uint32 NoTicks)
{
	if (OS_Control.CurrentTask == NULL_PTR)
	{
		return E_OS_STATE;
	}
	return TaskWait(OS_Control.CurrentTask->TaskID, NoTicks);
}

StatusType GetTaskState(TaskType TaskID, TaskStateRefType State)
{
	Task_ref* Task = Os_GetTask(TaskID);
	if ((Task == NULL_PTR) || (State == NULL_PTR))
	{
		return E_OS_ID;
	}
	*State = Task->TaskState;
	return E_OK;
}

StatusType Start_OS(void)
{
	uint8 iterator = 0U;
	StatusType Error_Status = E_OK;

	if (NumberOfConfiguredTasks > MAX_TASKS)
	{
		return E_OS_LIMIT;
	}

	/* os init */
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

	/* create tasks from config table in os_cfg */
	for (iterator = 0U; iterator < NumberOfConfiguredTasks; iterator++)
	{
		Task_ref* NewTask = &TasksPool[iterator];

		strcpy(NewTask->TaskName, TaskConfigTable[iterator].TaskName);
		NewTask->priority     = TaskConfigTable[iterator].Priority;
		NewTask->p_TaskEntry  = TaskConfigTable[iterator].TaskEntry;
		NewTask->Stack_Size   = TaskConfigTable[iterator].StackSize;
		NewTask->TaskClass    = TaskConfigTable[iterator].Class;
		NewTask->SchedType    = TaskConfigTable[iterator].SchedType;
		NewTask->HeldResCount = 0U;
		NewTask->HeldResHead  = NULL_PTR;
		NewTask->Restarted    = 0U;

		if (NewTask->TaskClass == TASK_BASIC)
		{
			NewTask->MaxActivations = TaskConfigTable[iterator].MaxActivations;
		}
		else
		{
			/* extended task 1 activation */
			NewTask->MaxActivations = 1U;
		}

		Error_Status = MYRTOS_Create_task(NewTask);
		if (Error_Status != E_OK)
		{
			return Error_Status;
		}

		if (TaskConfigTable[iterator].AutoStart != 0U)
		{
			(void)ActivateTask(NewTask->TaskID);
		}
	}

	/*----------------------------------------------------------------------*/
	/* start os sequence */
	OS_Control.OSmodeID = OsRunning;
	/* set default task (current task = idle task) */
	OS_Control.CurrentTask = IDLE_Task;
	OS_Control.CurrentTask->TaskState = RUNNING;

	MYRTOS_Update_Sch_teble();   /* build the Ready Queue */
	Decide_whatNext();
	if (OS_Control.NextTask != NULL_PTR)
	{
		OS_Control.CurrentTask = OS_Control.NextTask;
		OS_Control.NextTask = NULL_PTR;
	}

	/* start ticker 1 ms */
	HW_Init();        /* privileged */
	Start_Ticker();   /* privileged */

	/* Launch the first task via SVC exception return (fixes C4) */
	MYRTOS_OS_SVC_Set(SVC_StartOS);

	/* Unreachable on success */
	ShutdownOS(E_OS_ILLEGAL);
	return E_OS_ILLEGAL;
}

StatusType GetResource(Resource_t* Res)
{
	if ((__get_IPSR() != 0U) || (OS_Control.OSmodeID != OsRunning))
	{
		return Os_GetResource_Internal(Res);
	}
	return OS_SVC_Call(SVC_AquireMutex, (uint32)Res, 0U);
}

StatusType ReleaseResource(Resource_t* Res)
{
	if ((__get_IPSR() != 0U) || (OS_Control.OSmodeID != OsRunning))
	{
		return Os_ReleaseResource_Internal(Res);
	}
	return OS_SVC_Call(SVC_ReleaseMutex, (uint32)Res, 0U);
}

void ShutdownOS(StatusType Error)
{
	(void)Error;
	if (__get_IPSR() != 0U)
	{
		__disable_irq();
		OS_Control.OSmodeID = OSsuspend;
		Stop_Ticker();
		while (1);
	}
	else
	{
		/* Route through privileged SVC when called from unprivileged task (fixes C5) */
		MYRTOS_OS_SVC_Set(SVC_ShutdownOS);
		while (1);
	}
}

StatusType Schedule(void)
{
	if (__get_IPSR() != 0U)
	{
		return E_OS_CALLEVEL;   /* can't be called from ISR */
	}
	if (OS_Control.OSmodeID != OsRunning)
	{
		return E_OS_CALLEVEL;
	}

	return OS_SVC_Call(SVC_Schedule, 0U, 0U);
}

StatusType SetEvent(TaskType TaskID, EventMaskType Mask)
{
	if ((__get_IPSR() != 0U) || (OS_Control.OSmodeID != OsRunning))
	{
		return Os_SetEvent_Internal(TaskID, Mask);
	}
	return OS_SVC_Call(SVC_SetEvent, (uint32)TaskID, (uint32)Mask);
}

StatusType ClearEvent(EventMaskType Mask)
{
	if (__get_IPSR() != 0U)
	{
		return E_OS_CALLEVEL;
	}
	if (OS_Control.OSmodeID != OsRunning)
	{
		return E_OS_CALLEVEL;
	}
	return OS_SVC_Call(SVC_ClearEvent, (uint32)Mask, 0U);
}

StatusType GetEvent(TaskType TaskID, EventMaskRefType Event)
{
	if ((__get_IPSR() != 0U) || (OS_Control.OSmodeID != OsRunning))
	{
		return Os_GetEvent_Internal(TaskID, Event);
	}
	return OS_SVC_Call(SVC_GetEvent, (uint32)TaskID, (uint32)Event);
}

StatusType WaitEvent(EventMaskType Mask)
{
	if (__get_IPSR() != 0U)
	{
		return E_OS_CALLEVEL;
	}
	if (OS_Control.OSmodeID != OsRunning)
	{
		return E_OS_CALLEVEL;
	}
	return OS_SVC_Call(SVC_WaitEvent, (uint32)Mask, 0U);
}
