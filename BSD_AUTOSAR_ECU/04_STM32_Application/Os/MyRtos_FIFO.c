/*
 * MyRtos_FIFO.c
 *
 *  Created on: Sep 27, 2026
 *      Author: pc
 */

#include "MyRtos_FIFO.h"
#include "Std_Types.h"

/* *********************************** */
Buffer_status FIFO_init(FIFO_Buf_t* fifo, element_type* buff, unsigned int length)
{
	if ((fifo == NULL_PTR) || (buff == NULL_PTR) || (length == 0U))
	{
		return FIFO_NULL;
	}

	fifo->base = buff;
	fifo->head = fifo->base;
	fifo->tail = fifo->base;
	fifo->length = length;
	fifo->counter = 0U;

	return FIFO_NO_ERROR;
}

/* *********************************** */
Buffer_status FIFO_enqueue(FIFO_Buf_t* fifo, element_type item)
{
	if ((fifo == NULL_PTR) || (fifo->base == NULL_PTR) || (fifo->length == 0U) || (item == NULL_PTR))
	{
		return FIFO_NULL;
	}

	if (fifo->counter == fifo->length)
	{
		return FIFO_FULL;
	}

	*(fifo->tail) = item;
	fifo->counter++;

	if (fifo->tail == (fifo->base + fifo->length - 1U))
	{
		fifo->tail = fifo->base;
	}
	else
	{
		fifo->tail++;
	}

	return FIFO_NO_ERROR;
}

/* *********************************** */
Buffer_status FIFO_dequeue(FIFO_Buf_t* fifo, element_type* item)
{
	if ((fifo == NULL_PTR) || (fifo->base == NULL_PTR) || (fifo->length == 0U) || (item == NULL_PTR))
	{
		return FIFO_NULL;
	}

	if (fifo->counter == 0U)
	{
		return FIFO_EMPTY;
	}

	*item = *(fifo->head);
	fifo->counter--;

	if (fifo->head == (fifo->base + fifo->length - 1U))
	{
		fifo->head = fifo->base;
	}
	else
	{
		fifo->head++;
	}

	return FIFO_NO_ERROR;
}

/* *********************************** */
Buffer_status FIFO_is_full(FIFO_Buf_t* fifo)
{
	if ((fifo == NULL_PTR) || (fifo->head == NULL_PTR) || (fifo->base == NULL_PTR) || (fifo->tail == NULL_PTR))
	{
		return FIFO_NULL;
	}

	if (fifo->counter == fifo->length)
	{
		return FIFO_FULL;
	}

	return FIFO_NO_ERROR;
}
