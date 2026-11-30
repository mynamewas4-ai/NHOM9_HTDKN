#include "main.h"
#include "stdio.h"
#include "serial.h"
#include "motor.h"
#include "stm32f4xx.h"

// Using FMAX2 board designed by Dr.Hao 
#define FMAX2 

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
		MotorInit();
	
//		USART_DMA_Transmit((uint8_t*)"READY", sizeof("READY"));
		USART_SendBuffer((uint8_t*)"READY BLOCKING\r\n", sizeof("READY BLOCKING\r\n"));
//		USART_DMA_Transmit((uint8_t*)"READY DMA TX", sizeof("READY DMA TX"));
		SerialWrite((uint8_t*)"SPID", (uint8_t*)"000", (uint8_t*)"12345678");
		GPIOD->BSRRL = (1<<12)|(1<<13)|(1<<3)|(1<<2); // set PD12
	
		uint16_t pulse;
    while (1)
    {
			    char txBuffer[32];

    // Doc gia tri encoder tu CPLD qua FSMC
    uint16_t enc1 = encoder1;
    uint16_t enc2 = encoder2;

    // Chuyen gia tri sang chuoi ASCII
    int len = snprintf(txBuffer,
                       sizeof(txBuffer),
                       "ENC1: %u | ENC2: %u\r\n",
                       (unsigned int)enc1,
                       (unsigned int)enc2);

    // Gui chuoi qua USART
    if (len > 0 && len < sizeof(txBuffer))
    {
        USART_SendBuffer((uint8_t *)txBuffer, (uint16_t)len);
    }
		 for (volatile uint32_t i = 0; i < 1000000; i++);
//        if (SerialParse(&CBuffer))
//        {
//            if (memcmp(Command, "SPID", 4) == 0)
//            {
//							tProcess = SPID;
//						}
//            else if (memcmp(Command, "CTUN", 4) == 0)
//            {
//              tProcess = CTUN;
//            }
//						else if (memcmp(Command, "GPID", 4) == 0)
//            {
//              tProcess = GPID;
//            }
//						else if (memcmp(Command, "CSET", 4) == 0)
//            {
//              tProcess = CSET;
//            }
//						else if (memcmp(Command, "CRUN", 4) == 0)
//            {
//              tProcess = CRUN;
//            }
//						else if (memcmp(Command, "CRMS", 4) == 0)
//            {
//              tProcess = CRMS;
//            }
//        }
//				switch (tProcess)
//				{
//					case NONE:
//						//USART_SendBuffer((uint8_t*)"NONE", 4);
//						tProcess = NONE;
//						break;
//					case SPID:
//						USART_SendBuffer((uint8_t*)"SPID", 4);
//						pwm1_set_dir = 1;
//						USART_SendBuffer((uint8_t*)"motor 1 rottate cw", sizeof("motor 1 rottate cw"));
//						tProcess = NONE;
//						break;
//					case CTUN:
//						USART_SendBuffer((uint8_t*)"CTUN", 4);
//						pwm1_set_dir = 0;
//						USART_SendBuffer((uint8_t*)"motor 1 rottate ccw", sizeof("motor 1 rottate ccw"));
//						tProcess = NONE;
//						break;
//					case GPID:
//						USART_SendBuffer((uint8_t*)"GPID", 4);
//						pwm2_set_dir = 1;
//						USART_SendBuffer((uint8_t*)"motor 2 rottate cw", sizeof("motor 2 rottate cw"));
//						tProcess = NONE;
//						break;
//					case CSET:
//						USART_SendBuffer((uint8_t*)"CSET", 4);
//						pwm2_set_dir = 0;
//						USART_SendBuffer((uint8_t*)"motor 2 rottate ccw", sizeof("motor 2 rottate ccw"));
//						tProcess = NONE;
//						break;
//					case CRUN:
//						USART_SendBuffer((uint8_t*)"CRUN", 4);
//						pwm1_dutyCycle = 800;
//						USART_SendBuffer((uint8_t*)"motor 1 duty cycle 80", sizeof("motor 1 duty cycle 80"));
//						tProcess = NONE;
//						break;
//					case CRMS:
//						USART_SendBuffer((uint8_t*)"CRMS", 4);
//						pwm2_dutyCycle = 500;
//						USART_SendBuffer((uint8_t*)"motor 2 duty cycle 50", sizeof("motor 2 duty cycle 50"));
//						tProcess = NONE;
//						break;
//		  	}
    }
}
