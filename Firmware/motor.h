#ifndef _MOTOR_H
#define _MOTOR_H

#include "fsmc.h"
#include "pid.h"
#include <stdint.h>
#include <stdbool.h>

/* FSMC CPLD Register offsets (16-bit word addresses) */
#define ENC1_ADDR       0x0000U
#define ENC2_ADDR       0x0002U
#define PWM1_DUTY_ADDR  0x0010U
#define PWM1_DIR_ADDR   0x0011U
#define PWM2_DUTY_ADDR  0x0012U
#define PWM2_DIR_ADDR   0x0013U

/* Memory-mapped FSMC access */
#define encoder1        (*((volatile uint16_t *)getBank1Adress_16(ENC1_ADDR)))
#define encoder2        (*((volatile uint16_t *)getBank1Adress_16(ENC2_ADDR)))
#define pwm1_dutyCycle  (*((volatile uint16_t *)getBank1Adress_16(PWM1_DUTY_ADDR)))
#define pwm1_set_dir    (*((volatile uint16_t *)getBank1Adress_16(PWM1_DIR_ADDR)))
#define pwm2_dutyCycle  (*((volatile uint16_t *)getBank1Adress_16(PWM2_DUTY_ADDR)))
#define pwm2_set_dir    (*((volatile uint16_t *)getBank1Adress_16(PWM2_DIR_ADDR)))

/* Motor identifiers */
#define MOTOR_1                 1U
#define MOTOR_2                 2U
#define NUM_MOTORS              2U

/* CPLD PWM & Encoder configuration (see MAX II/pwm_generator.v & encoder_1ch.v) */
#define MOTOR_PWM_MAX           1000U
#define MOTOR_DIR_CW            0U
#define MOTOR_DIR_CCW           1U
#define MOTOR_ENC_RESET_CENTER  32768U

/* Control loop & telemetry rates */
#define MOTOR_SAMPLE_DT_S       0.01f   /* 10 ms PID control loop (100 Hz) */
#define MOTOR_GRAPH_DECIMATION  5U      /* 5 * 10 ms = 50 ms (matches GUI 0.05 s/sample) */
#define MOTOR_TUNING_POINTS     100U    /* 5.0 s step response capture */
#define MOTOR_RMS_POINTS        200U    /* 10.0 s rolling velocity history */

/* Encoder CPR (4x quadrature in MAX II/encoder_1ch.v, no gearbox):
 * 11 PPR * 4 (quadrature) * 1 (no gearbox) = 44 counts/rev. */
#define MOTOR_ENC_PPR           11U
#define MOTOR_ENC_QUAD          4U
#define MOTOR_GEAR_RATIO        103U
#define MOTOR_ENC_CPR           ((float)(MOTOR_ENC_PPR * MOTOR_ENC_QUAD * MOTOR_GEAR_RATIO))

/* Adaptive multi-tick velocity estimation (50 ms at high speed .. 200 ms at low speed) */
#define MOTOR_VEL_MIN_TICKS     5U
#define MOTOR_VEL_MAX_TICKS     20U
#define MOTOR_VEL_TARGET_COUNTS 8
#define MOTOR_VEL_EMA_ALPHA     0.20f
#define MOTOR_DUTY_SLEW_STEP    35      /* Max PWM duty change per 10 ms tick (0..1000) */

typedef enum {
    MOTOR_MODE_IDLE   = 0,
    MOTOR_MODE_TUNING = 1,
    MOTOR_MODE_RUN    = 2
} MotorMode_t;

typedef struct {
    PID_Controller_t pid;
    volatile MotorMode_t mode;
    volatile uint8_t  targetDir;
    volatile uint16_t targetVel;
    volatile uint16_t tunTargetVel;
    volatile uint16_t currentVel;
    volatile uint16_t currentDuty;
    uint16_t prevEncCount;
    int16_t  encDeltaHist[MOTOR_VEL_MAX_TICKS];
    uint8_t  encHistIdx;
    uint8_t  encHistCount;
    float    filteredVelRpm;
    uint8_t  decimationCnt;

    /* Step-response buffer (CTUN / GPID) */
    uint16_t tunBuf[MOTOR_TUNING_POINTS];
    volatile uint16_t tunCount;

    /* Continuous run velocity ring buffer & RMS tracking (CRUN / GRMS) */
    uint16_t runBuf[MOTOR_RMS_POINTS];
    volatile uint16_t runHead;
    volatile uint16_t runCount;
    float    sumSqErr;
    uint32_t rmsSamples;
} MotorControl_t;

void     MotorInit(void);
void     Motor_ResetHardware(void);
void     Motor_Stop(uint8_t motorId);
void     Motor_SetCommand(uint8_t motorId, int16_t signedDuty);
void     Motor_SetPID(uint8_t motorId, float kp, float ki, float kd);
void     Motor_SetDirection(uint8_t motorId, uint8_t dir);
void     Motor_SetTargetVel(uint8_t motorId, uint16_t velRef);
void     Motor_StartTuning(uint8_t motorId);
void     Motor_StartRun(uint8_t motorId);
void     Motor_ControlTick10ms(void);
uint16_t Motor_GetTuningSnapshot(uint8_t motorId, uint16_t *outBuf, uint16_t maxLen);
uint16_t Motor_GetRunSnapshot(uint8_t motorId, uint16_t *outBuf, uint16_t maxLen, uint16_t *outRms);

#endif
