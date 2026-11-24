#ifndef _SERIAL_H
#define _SERIAL_H
#include "usart.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>


// funcs
void SerialInit(CircularBuffer *pCBuffer);
bool SerialParse(CircularBuffer *pCBuffer);
bool SerialWrite(uint8_t *pCommand, uint8_t *pOption, uint8_t *pData);
#endif