#ifndef _CB_H
#define _CB_H
#include "stdint.h"
#include "stdbool.h"

#define CBUFFER_SIZE 1024

typedef struct{
	volatile uint8_t buffer[CBUFFER_SIZE];
	volatile uint8_t head;
	volatile uint8_t tail;
	volatile uint8_t count;
}CircularBuffer;

void init_buffer(CircularBuffer *cb);
bool bufferPush(CircularBuffer *cb, uint8_t data);
bool bufferPushArray(CircularBuffer *cb, uint8_t *data, uint8_t length);
bool bufferPop(CircularBuffer *cb, uint8_t *data);
bool bufferPopArray(CircularBuffer *cb, uint8_t *data, uint8_t length);
bool bufferPeek(CircularBuffer *cb, uint8_t *data);
bool bufferPeekArray(CircularBuffer *cb, uint8_t *data, uint8_t length);

#endif