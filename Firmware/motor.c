#include "motor.h"
#include "stm32f4xx.h"

void MotorInit()
{
	FSMC_Init();
	//Init reset pin, 
	GPIOD->MODER   &= ~((3U<<(13*2))|(3U<<(12*2))|(3U<<(3*2))|(3U<<(2*2)));
	GPIOD->MODER   |= ((1U<<(13*2))|(1U<<(12*2))|(1U<<(3*2))|(1U<<(2*2)));
	GPIOD->OSPEEDR &= ~((3U<<(13*2))|(3U<<(12*2))|(3U<<(3*2))|(3U<<(2*2)));
	GPIOD->MODER   |= ((2U<<(13*2))|(2U<<(12*2))|(2U<<(3*2))|(2U<<(2*2)));
}
	
void EncoderReset()
{
	
}
void PWMReset()
{
	
}

void MotorSetDuty(uint16_t duty);
void MotorSetDie(uint8_t dir);