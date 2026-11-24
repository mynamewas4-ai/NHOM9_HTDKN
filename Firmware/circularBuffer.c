#include "circularBuffer.h"

void init_buffer(CircularBuffer *cb)
{
	cb->count = 0;
	cb->head = 0;
	cb->tail = 0;
}

bool bufferPush(CircularBuffer *cb, uint8_t data)
{
	if (cb->count == CBUFFER_SIZE)
			return false;
	else
	{
		cb->buffer[cb->head]= data;
		cb->head = (cb->head + 1) % CBUFFER_SIZE;
		cb->count++;
		return true;
	}
}

bool bufferPushArray(CircularBuffer *cb, uint8_t *data, uint8_t length)
{
	if ((cb->count == CBUFFER_SIZE) || (length + cb->count > CBUFFER_SIZE))
		return false;
	else
	{
		for (int i=0;i<length;i++)
		{
			cb->buffer[cb->head] = data[i];
			cb->head = (cb->head + 1) % CBUFFER_SIZE;
			cb->count++;
		}
		return true;
	}
}

bool bufferPop(CircularBuffer *cb, uint8_t *data)
{
	if (cb->count == 0)
			return false;
	else 
	{
		*data = cb->buffer[cb->tail];
		cb->tail = (cb->tail + 1) % CBUFFER_SIZE;
		cb->count--;
		return true;
	}
}

bool bufferPopArray(CircularBuffer *cb, uint8_t *data, uint8_t length)
{
	if ((cb->count == 0) || (length > cb->count))
			return false;
	else
	{
		for (int i=0;i<length;i++)
		{
			data[i] = cb->buffer[cb->tail];
			cb->tail = (cb->tail + 1) % CBUFFER_SIZE;
			cb->count--;
		}
		return true;
	}
}

bool bufferPeek(CircularBuffer *cb, uint8_t *data)
{
	if (cb->count == 0)
		return false;
	*data = cb->buffer[cb->tail];
	return true;
}

bool bufferPeekArray(CircularBuffer *cb, uint8_t *data, uint8_t length)
{
	if ((cb->count == 0) && (cb->count > length))
		return false;
	else
	{
		for (int i=0;i<length;i++)
		{
			uint8_t index = (cb->tail + i) % CBUFFER_SIZE;
			data[i] = cb->buffer[index];
		}
		return true;
	}
}