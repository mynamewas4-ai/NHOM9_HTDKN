#ifndef _MOTOR_H
#define _MOTOR_H

#include "fsmc.h"
#include <stdint.h>
#include <stdbool.h>

/* Register addresses */
#define ENC1_ADDR       0x0000U
#define ENC2_ADDR       0x0002U
#define PWM1_DUTY_ADDR  0x0010U
#define PWM1_DIR_ADDR   0x0011U
#define PWM2_DUTY_ADDR  0x0012U
#define PWM2_DIR_ADDR   0x0013U

/* Register access */
#define encoder1        (*((volatile uint16_t *)getBank1Adress_16(ENC1_ADDR)))
#define encoder2        (*((volatile uint16_t *)getBank1Adress_16(ENC2_ADDR)))
#define pwm1_dutyCycle  (*((volatile uint16_t *)getBank1Adress_16(PWM1_DUTY_ADDR)))
#define pwm1_set_dir    (*((volatile uint16_t *)getBank1Adress_16(PWM1_DIR_ADDR)))
#define pwm2_dutyCycle  (*((volatile uint16_t *)getBank1Adress_16(PWM2_DUTY_ADDR)))
#define pwm2_set_dir    (*((volatile uint16_t *)getBank1Adress_16(PWM2_DIR_ADDR)))
	
// Motor typedef
typedef struct
{
	uint16_t PulseCount;
	uint16_t DutyCycle;
	bool Direction;
}MotorTypedef_t;


void inline Encoder_Reset();
void inline Encoder_Reset();
void inline PWM_Disable();
void inline PWM_Disable();

void MotorInit();
void MotorSetDuty(uint16_t duty);
void MotorSetDie(uint8_t dir);

#endif