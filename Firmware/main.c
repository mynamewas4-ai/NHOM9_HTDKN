#include "main.h"
#include "serial.h"

// global variables
extern uint8_t Command[4];
extern uint8_t Option[3];
extern uint8_t Data[8];

// local variables
CircularBuffer CBuffer;
Process_t tProcess =  NONE;

int main()
{
		SerialInit(&CBuffer);
//		USART_DMA_Transmit((uint8_t*)"READY", sizeof("READY"));
		USART_SendBuffer((uint8_t*)"READY BLOCKING\r\n", sizeof("READY BLOCKING\r\n"));
//		USART_DMA_Transmit((uint8_t*)"READY DMA TX", sizeof("READY DMA TX"));
		SerialWrite((uint8_t*)"SPID", (uint8_t*)"000", (uint8_t*)"12345678");
    while (1)
    {
        if (SerialParse(&CBuffer))
        {
            if (memcmp(Command, "SPID", 4) == 0)
            {
							tProcess = SPID;
						}
            else if (memcmp(Command, "CTUN", 4) == 0)
            {
              tProcess = CTUN;
            }
						else if (memcmp(Command, "GPID", 4) == 0)
            {
              tProcess = GPID;
            }
						else if (memcmp(Command, "CSET", 4) == 0)
            {
              tProcess = CSET;
            }
						else if (memcmp(Command, "CRUN", 4) == 0)
            {
              tProcess = CRUN;
            }
						else if (memcmp(Command, "CRMS", 4) == 0)
            {
              tProcess = CRMS;
            }
        }
				switch (tProcess)
				{
					case NONE:
						//USART_SendBuffer((uint8_t*)"NONE", 4);
						tProcess = NONE;
						break;
					case SPID:
						USART_SendBuffer((uint8_t*)"SPID", 4);
						tProcess = NONE;
						break;
					case CTUN:
						USART_SendBuffer((uint8_t*)"CTUN", 4);
						tProcess = NONE;
						break;
					case GPID:
						USART_SendBuffer((uint8_t*)"GPID", 4);
						tProcess = NONE;
						break;
					case CSET:
						USART_SendBuffer((uint8_t*)"CSET", 4);
						tProcess = NONE;
						break;
					case CRUN:
						USART_SendBuffer((uint8_t*)"CRUN", 4);
						tProcess = NONE;
						break;
					case CRMS:
						USART_SendBuffer((uint8_t*)"CRMS", 4);
						tProcess = NONE;
						break;
		  	}
    }
}
