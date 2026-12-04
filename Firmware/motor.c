#include "motor.h"
#include "stm32f4xx.h"
#include <math.h>
#include <stdlib.h>

#define CPLD_RESET_PINS_MASK ((1U << 13) | (1U << 12) | (1U << 3) | (1U << 2))

static MotorControl_t g_motors[NUM_MOTORS];

static uint32_t motor_enter_critical(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    return primask;
}

static void motor_exit_critical(uint32_t primask)
{
    __set_PRIMASK(primask);
}

static MotorControl_t *motor_get_ctx(uint8_t motorId)
{
    if (motorId == MOTOR_1) {
        return &g_motors[0];
    }
    if (motorId == MOTOR_2) {
        return &g_motors[1];
    }
    return NULL;
}

static uint16_t motor_read_raw_encoder(uint8_t motorId)
{
    if (motorId == MOTOR_1) {
        return encoder1;
    }
    return encoder2;
}

static void motor_write_pwm_hw(uint8_t motorId, uint16_t duty, uint16_t dir)
{
    if (duty > MOTOR_PWM_MAX) {
        duty = MOTOR_PWM_MAX;
    }
    if (motorId == MOTOR_1) {
        pwm1_set_dir   = dir & 0x0001U;
        pwm1_dutyCycle = duty;
    } else if (motorId == MOTOR_2) {
        pwm2_set_dir   = dir & 0x0001U;
        pwm2_dutyCycle = duty;
    }
}

void Motor_ResetHardware(void)
{
    /* Pulse active-low CPLD reset pins (PD2, PD3, PD12, PD13) */
    GPIOD->BSRRH = CPLD_RESET_PINS_MASK;
    for (volatile uint32_t i = 0U; i < 2000U; i++) {
    }
    GPIOD->BSRRL = CPLD_RESET_PINS_MASK;
    for (volatile uint32_t i = 0U; i < 2000U; i++) {
    }

    motor_write_pwm_hw(MOTOR_1, 0U, MOTOR_DIR_CW);
    motor_write_pwm_hw(MOTOR_2, 0U, MOTOR_DIR_CW);
}

static void motor_reset_vel_history(MotorControl_t *ctx, uint8_t motorId)
{
    ctx->prevEncCount   = motor_read_raw_encoder(motorId);
    ctx->encHistIdx     = 0U;
    ctx->encHistCount   = 0U;
    ctx->filteredVelRpm = 0.0f;
    for (uint8_t i = 0U; i < MOTOR_VEL_MAX_TICKS; i++) {
        ctx->encDeltaHist[i] = 0;
    }
}

void MotorInit(void)
{
    FSMC_Init();

    /* Configure PD2, PD3, PD12, PD13 as push-pull outputs (High speed) for CPLD reset lines */
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;

    GPIOD->MODER &= ~((3U << (13U * 2U)) | (3U << (12U * 2U)) |
                      (3U << (3U * 2U))  | (3U << (2U * 2U)));
    GPIOD->MODER |=  ((1U << (13U * 2U)) | (1U << (12U * 2U)) |
                      (1U << (3U * 2U))  | (1U << (2U * 2U)));

    GPIOD->OTYPER &= ~CPLD_RESET_PINS_MASK;

    GPIOD->OSPEEDR &= ~((3U << (13U * 2U)) | (3U << (12U * 2U)) |
                        (3U << (3U * 2U))  | (3U << (2U * 2U)));
    GPIOD->OSPEEDR |=  ((2U << (13U * 2U)) | (2U << (12U * 2U)) |
                        (2U << (3U * 2U))  | (2U << (2U * 2U)));

    GPIOD->PUPDR &= ~((3U << (13U * 2U)) | (3U << (12U * 2U)) |
                      (3U << (3U * 2U))  | (3U << (2U * 2U)));

    Motor_ResetHardware();

    /* Initialize Motor 1 defaults */
    PID_Init(&g_motors[0].pid, 0.80f, 0.30f, 0.008f, 0.0f, (float)MOTOR_PWM_MAX);
    g_motors[0].mode           = MOTOR_MODE_IDLE;
    g_motors[0].targetDir      = MOTOR_DIR_CW;
    g_motors[0].targetVel      = 500U;
    g_motors[0].tunTargetVel   = 500U;
    g_motors[0].currentVel     = 0U;
    g_motors[0].currentDuty    = 0U;
    motor_reset_vel_history(&g_motors[0], MOTOR_1);
    g_motors[0].decimationCnt  = 0U;
    g_motors[0].tunCount       = 0U;
    g_motors[0].runHead        = 0U;
    g_motors[0].runCount       = 0U;
    g_motors[0].sumSqErr       = 0.0f;
    g_motors[0].rmsSamples     = 0U;

    /* Initialize Motor 2 defaults */
    PID_Init(&g_motors[1].pid, 0.80f, 0.30f, 0.008f, 0.0f, (float)MOTOR_PWM_MAX);
    g_motors[1].mode           = MOTOR_MODE_IDLE;
    g_motors[1].targetDir      = MOTOR_DIR_CW;
    g_motors[1].targetVel      = 600U;
    g_motors[1].tunTargetVel   = 600U;
    g_motors[1].currentVel     = 0U;
    g_motors[1].currentDuty    = 0U;
    motor_reset_vel_history(&g_motors[1], MOTOR_2);
    g_motors[1].decimationCnt  = 0U;
    g_motors[1].tunCount       = 0U;
    g_motors[1].runHead        = 0U;
    g_motors[1].runCount       = 0U;
    g_motors[1].sumSqErr       = 0.0f;
    g_motors[1].rmsSamples     = 0U;
}

void Motor_SetCommand(uint8_t motorId, int16_t signedDuty)
{
    uint16_t dir = (signedDuty >= 0) ? MOTOR_DIR_CW : MOTOR_DIR_CCW;
    int32_t  mag = (signedDuty >= 0) ? (int32_t)signedDuty : -(int32_t)signedDuty;
    if (mag > (int32_t)MOTOR_PWM_MAX) {
        mag = (int32_t)MOTOR_PWM_MAX;
    }
    motor_write_pwm_hw(motorId, (uint16_t)mag, dir);

    MotorControl_t *ctx = motor_get_ctx(motorId);
    if (ctx) {
        ctx->currentDuty = (uint16_t)mag;
    }
}

void Motor_Stop(uint8_t motorId)
{
    MotorControl_t *ctx = motor_get_ctx(motorId);
    if (!ctx) {
        return;
    }
    uint32_t primask = motor_enter_critical();
    ctx->mode        = MOTOR_MODE_IDLE;
    ctx->currentDuty = 0U;
    PID_Reset(&ctx->pid);
    motor_write_pwm_hw(motorId, 0U, ctx->targetDir);
    motor_exit_critical(primask);
}

void Motor_SetPID(uint8_t motorId, float kp, float ki, float kd)
{
    MotorControl_t *ctx = motor_get_ctx(motorId);
    if (!ctx) {
        return;
    }
    uint32_t primask = motor_enter_critical();
    PID_SetGains(&ctx->pid, kp, ki, kd);
    motor_exit_critical(primask);
}

void Motor_SetDirection(uint8_t motorId, uint8_t dir)
{
    MotorControl_t *ctx = motor_get_ctx(motorId);
    if (!ctx) {
        return;
    }
    uint32_t primask = motor_enter_critical();
    ctx->targetDir = (dir != 0U) ? MOTOR_DIR_CCW : MOTOR_DIR_CW;
    motor_exit_critical(primask);
}

void Motor_SetTargetVel(uint8_t motorId, uint16_t velRef)
{
    MotorControl_t *ctx = motor_get_ctx(motorId);
    if (!ctx) {
        return;
    }
    uint32_t primask = motor_enter_critical();
    ctx->targetVel = velRef;
    if (velRef == 0U && ctx->mode == MOTOR_MODE_RUN) {
        ctx->mode        = MOTOR_MODE_IDLE;
        ctx->currentDuty = 0U;
        PID_Reset(&ctx->pid);
        motor_write_pwm_hw(motorId, 0U, ctx->targetDir);
    }
    motor_exit_critical(primask);
}

void Motor_StartTuning(uint8_t motorId)
{
    MotorControl_t *ctx = motor_get_ctx(motorId);
    if (!ctx) {
        return;
    }
    uint32_t primask = motor_enter_critical();
    PID_Reset(&ctx->pid);
    ctx->tunTargetVel  = (ctx->targetVel > 0U) ? ctx->targetVel : ((motorId == MOTOR_1) ? 500U : 600U);
    ctx->tunCount      = 0U;
    ctx->decimationCnt = 0U;
    ctx->currentDuty   = 0U;
    motor_reset_vel_history(ctx, motorId);
    ctx->mode          = MOTOR_MODE_TUNING;
    motor_exit_critical(primask);
}

void Motor_StartRun(uint8_t motorId)
{
    MotorControl_t *ctx = motor_get_ctx(motorId);
    if (!ctx) {
        return;
    }
    uint32_t primask = motor_enter_critical();
    PID_Reset(&ctx->pid);
    ctx->runHead       = 0U;
    ctx->runCount      = 0U;
    ctx->sumSqErr      = 0.0f;
    ctx->rmsSamples    = 0U;
    ctx->decimationCnt = 0U;
    ctx->currentDuty   = 0U;
    motor_reset_vel_history(ctx, motorId);
    ctx->mode          = (ctx->targetVel > 0U) ? MOTOR_MODE_RUN : MOTOR_MODE_IDLE;
    if (ctx->mode == MOTOR_MODE_IDLE) {
        motor_write_pwm_hw(motorId, 0U, ctx->targetDir);
    }
    motor_exit_critical(primask);
}

/* Adaptive multi-tick window velocity estimator (50 ms at high speed, up to 200 ms at low speed) */
static float motor_update_velocity_rpm(uint8_t motorId, MotorControl_t *ctx)
{
    uint16_t currEnc = motor_read_raw_encoder(motorId);
    int16_t  delta   = (int16_t)(currEnc - ctx->prevEncCount);
    ctx->prevEncCount = currEnc;

    ctx->encDeltaHist[ctx->encHistIdx] = delta;
    ctx->encHistIdx = (uint8_t)((ctx->encHistIdx + 1U) % MOTOR_VEL_MAX_TICKS);
    if (ctx->encHistCount < MOTOR_VEL_MAX_TICKS) {
        ctx->encHistCount++;
    }

    int32_t sumTicks  = 0;
    uint8_t usedTicks = 0U;
    uint8_t pos       = ctx->encHistIdx;
    for (uint8_t i = 0U; i < ctx->encHistCount; i++) {
        pos = (pos == 0U) ? (uint8_t)(MOTOR_VEL_MAX_TICKS - 1U) : (uint8_t)(pos - 1U);
        sumTicks += ctx->encDeltaHist[pos];
        usedTicks++;

        int32_t absSum = (sumTicks >= 0) ? sumTicks : -sumTicks;
        if ((usedTicks >= MOTOR_VEL_MIN_TICKS) && (absSum >= MOTOR_VEL_TARGET_COUNTS)) {
            break;
        }
    }

    float absTicks = (sumTicks >= 0) ? (float)sumTicks : (float)(-sumTicks);
    float windowDt = (float)usedTicks * MOTOR_SAMPLE_DT_S;
    float rawRpm   = (windowDt > 0.0f) ? ((absTicks * 60.0f) / (MOTOR_ENC_CPR * windowDt)) : 0.0f;

    ctx->filteredVelRpm += MOTOR_VEL_EMA_ALPHA * (rawRpm - ctx->filteredVelRpm);
    if ((sumTicks == 0) && (ctx->filteredVelRpm < 0.5f)) {
        ctx->filteredVelRpm = 0.0f;
    }

    return ctx->filteredVelRpm;
}

static void motor_step_10ms(uint8_t motorId, MotorControl_t *ctx)
{
    float    velRpm  = motor_update_velocity_rpm(motorId, ctx);
    uint16_t measVel = (uint16_t)(velRpm + 0.5f);
    ctx->currentVel  = measVel;

    if (ctx->mode == MOTOR_MODE_IDLE) {
        motor_write_pwm_hw(motorId, 0U, ctx->targetDir);
        ctx->currentDuty = 0U;
        return;
    }

    uint16_t setpoint   = (ctx->mode == MOTOR_MODE_TUNING) ? ctx->tunTargetVel : ctx->targetVel;
    float    outDuty    = PID_Compute(&ctx->pid, (float)setpoint, velRpm, MOTOR_SAMPLE_DT_S);
    int16_t  targetDuty = (int16_t)(outDuty + 0.5f);
    if (targetDuty < 0) {
        targetDuty = 0;
    }
    if (targetDuty > (int16_t)MOTOR_PWM_MAX) {
        targetDuty = (int16_t)MOTOR_PWM_MAX;
    }

    /* Slew-rate limit PWM transitions to eliminate mechanical jerking */
    int16_t prevDuty = (int16_t)ctx->currentDuty;
    int16_t diffDuty = targetDuty - prevDuty;
    if (diffDuty > (int16_t)MOTOR_DUTY_SLEW_STEP) {
        targetDuty = prevDuty + (int16_t)MOTOR_DUTY_SLEW_STEP;
    } else if (diffDuty < -(int16_t)MOTOR_DUTY_SLEW_STEP) {
        targetDuty = prevDuty - (int16_t)MOTOR_DUTY_SLEW_STEP;
    }

    ctx->currentDuty = (uint16_t)targetDuty;
    motor_write_pwm_hw(motorId, (uint16_t)targetDuty, ctx->targetDir);

    /* Decimate 5 * 10 ms = 50 ms for GUI telemetry graph */
    ctx->decimationCnt++;
    if (ctx->decimationCnt >= MOTOR_GRAPH_DECIMATION) {
        ctx->decimationCnt = 0U;

        if (ctx->mode == MOTOR_MODE_TUNING) {
            if (ctx->tunCount < MOTOR_TUNING_POINTS) {
                ctx->tunBuf[ctx->tunCount] = measVel;
                ctx->tunCount++;
            }
            if (ctx->tunCount >= MOTOR_TUNING_POINTS) {
                /* Step response capture finished: safely stop motor */
                ctx->mode        = MOTOR_MODE_IDLE;
                ctx->currentDuty = 0U;
                PID_Reset(&ctx->pid);
                motor_write_pwm_hw(motorId, 0U, ctx->targetDir);
            }
        } else if (ctx->mode == MOTOR_MODE_RUN) {
            ctx->runBuf[ctx->runHead] = measVel;
            ctx->runHead = (uint16_t)((ctx->runHead + 1U) % MOTOR_RMS_POINTS);
            if (ctx->runCount < MOTOR_RMS_POINTS) {
                ctx->runCount++;
            }

            float err = (float)setpoint - velRpm;
            ctx->sumSqErr += err * err;
            ctx->rmsSamples++;
        }
    }
}

void Motor_ControlTick10ms(void)
{
    motor_step_10ms(MOTOR_1, &g_motors[0]);
    motor_step_10ms(MOTOR_2, &g_motors[1]);
}

uint16_t Motor_GetTuningSnapshot(uint8_t motorId, uint16_t *outBuf, uint16_t maxLen)
{
    MotorControl_t *ctx = motor_get_ctx(motorId);
    if (!ctx || !outBuf || maxLen == 0U) {
        return 0U;
    }

    uint32_t primask = motor_enter_critical();
    uint16_t count   = ctx->tunCount;
    if (count > maxLen) {
        count = maxLen;
    }
    for (uint16_t i = 0U; i < count; i++) {
        outBuf[i] = ctx->tunBuf[i];
    }
    motor_exit_critical(primask);
    return count;
}

uint16_t Motor_GetRunSnapshot(uint8_t motorId, uint16_t *outBuf, uint16_t maxLen, uint16_t *outRms)
{
    MotorControl_t *ctx = motor_get_ctx(motorId);
    if (!ctx || !outBuf || maxLen == 0U) {
        if (outRms) {
            *outRms = 0U;
        }
        return 0U;
    }

    uint32_t primask = motor_enter_critical();
    uint16_t count   = ctx->runCount;
    uint16_t head    = ctx->runHead;
    float    sumSq   = ctx->sumSqErr;
    uint32_t nSamp   = ctx->rmsSamples;

    uint16_t startIdx = (count < MOTOR_RMS_POINTS) ? 0U : head;
    uint16_t copyLen  = (count > maxLen) ? maxLen : count;
    for (uint16_t i = 0U; i < copyLen; i++) {
        uint16_t idx = (uint16_t)((startIdx + i) % MOTOR_RMS_POINTS);
        outBuf[i] = ctx->runBuf[idx];
    }
    motor_exit_critical(primask);

    if (outRms) {
        if (nSamp > 0U) {
            float rms = sqrtf(sumSq / (float)nSamp);
            *outRms = (uint16_t)(rms + 0.5f);
        } else {
            *outRms = 0U;
        }
    }
    return copyLen;
}
