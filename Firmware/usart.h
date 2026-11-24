#ifndef _USART_H
#define _USART_H
#include "stdint.h"
#include "stdbool.h"
#include "circularBuffer.h"

void USART_Init();
void USART_SendBuffer(const uint8_t *data, uint8_t length);

void USART_DMA_RX_Init(CircularBuffer *pCBuffer);
void USART_DMA_TX_Init();
bool USART_DMA_Transmit(const uint8_t *pBuff, uint8_t length);
bool USART_DMA_TX_IsBusy();

#endif