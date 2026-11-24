#include "serial.h"
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define STX 0x02U
#define ETX 0x03U
#define ACK 0x06
#define SYN 0x16
#define PACKET_LENGTH 18

static uint8_t txPacket[PACKET_LENGTH];
uint8_t rxPacket[PACKET_LENGTH];

uint8_t Command[4];
uint8_t Option[3];
uint8_t Data[8];

void SerialInit(CircularBuffer *pCBuffer)
{
		init_buffer(pCBuffer);
		USART_Init();
		USART_DMA_RX_Init(pCBuffer);
		USART_DMA_TX_Init();
}

bool SerialWrite(uint8_t *pCommand, uint8_t *pOption, uint8_t *pData)
{
		if (USART_DMA_TX_IsBusy())
			return false;
		
		txPacket[0] = STX;
		memcpy(&txPacket[1], pCommand, 4);
		memcpy(&txPacket[5], pOption, 3);
		memcpy(&txPacket[8], pData, 8);
		txPacket[16] = SYN;
		txPacket[17] = ETX;
		
		return USART_DMA_Transmit(txPacket, PACKET_LENGTH);
}

bool SerialParse(CircularBuffer *pCBuffer)
{
	uint8_t discard[PACKET_LENGTH];
	
	while(pCBuffer->count > 0)
	{
		if (pCBuffer->buffer[pCBuffer->tail] == STX)
				break;  // reach new packet
		bufferPop(pCBuffer,&discard[0]);
	}
	
	if (pCBuffer->count == 0)
		return false;
	
	if (pCBuffer->count < PACKET_LENGTH)  // not enough bytes in rx packet
		return false;
	
	if (bufferPeekArray(pCBuffer, rxPacket, 18))
	{
		if ((rxPacket[0] == STX) && (rxPacket[17] == ETX) && ((rxPacket[16] == SYN) || (rxPacket[16] == ACK)))
			{
				memcpy(Command, &rxPacket[1], 4);
				memcpy(Option, &rxPacket[5], 3);
				memcpy(Data, &rxPacket[8], 8);
			
				return bufferPopArray(pCBuffer, discard, PACKET_LENGTH);
			}
		else
		{
				// invalid packet, discard first byte
				bufferPop(pCBuffer, &discard[0]);
				return false;
		}
	}
	else	
		return false;
}