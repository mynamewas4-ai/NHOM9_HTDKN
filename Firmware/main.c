#include "main.h"
#include "serial.h"
#include "motor.h"
#include "timer.h"
#include "stm32f4xx.h"
#include <string.h>

/* Using FMAX2 board designed by Dr.Hao */
#define FMAX2

#define SNAPSHOT_BUF_MAX ((MOTOR_RMS_POINTS > MOTOR_TUNING_POINTS) ? MOTOR_RMS_POINTS : MOTOR_TUNING_POINTS)

static CircularBuffer CBuffer;
static uint16_t g_txSampleBuf[SNAPSHOT_BUF_MAX];

static float decode_kd_value(uint8_t intPart, uint8_t fracPart, uint8_t expByte)
{
    float scale = 1.0f;
    uint8_t maxExp = (expByte > 6U) ? 6U : expByte;
    for (uint8_t i = 0U; i < maxExp; i++) {
        scale *= 10.0f;
    }
    return (float)intPart + ((float)fracPart / scale);
}

static void handle_command(void)
{
    uint8_t motorId = Option[0];
    if ((motorId != MOTOR_1) && (motorId != MOTOR_2)) {
        SerialSendNak(Command, Option);
        return;
    }

    if (memcmp(Command, "SPID", 4U) == 0) {
        float kp = (float)Data[0] + ((float)Data[1] / 10.0f);
        float ki = (float)Data[2] + ((float)Data[3] / 10.0f);
        float kd = decode_kd_value(Data[4], Data[5], Data[6]);
        Motor_SetPID(motorId, kp, ki, kd);
        SerialSendAck(Command, Option, Data);
    } else if (memcmp(Command, "CTUN", 4U) == 0) {
        Motor_StartTuning(motorId);
        SerialSendAck(Command, Option, Data);
    } else if (memcmp(Command, "GPID", 4U) == 0) {
        uint16_t snapLen = Motor_GetTuningSnapshot(motorId, g_txSampleBuf, MOTOR_TUNING_POINTS);
        if (snapLen == 0U) {
            SerialSendGraphPoint((const uint8_t *)"GPID", motorId, 1U, 0U, 0U, 0U);
        } else {
            for (uint16_t i = 0U; i < snapLen; i++) {
                SerialSendGraphPoint((const uint8_t *)"GPID", motorId, snapLen, i, 0U, g_txSampleBuf[i]);
            }
        }
    } else if (memcmp(Command, "CSET", 4U) == 0) {
        uint16_t velRef = (uint16_t)(((uint16_t)Data[4] << 8U) | Data[5]);
        Motor_SetDirection(motorId, Option[1]);
        Motor_SetTargetVel(motorId, velRef);
        SerialSendAck(Command, Option, Data);
    } else if (memcmp(Command, "CRUN", 4U) == 0) {
        Motor_StartRun(motorId);
        SerialSendAck(Command, Option, Data);
    } else if (memcmp(Command, "GRMS", 4U) == 0) {
        uint16_t rmsVal  = 0U;
        uint16_t snapLen = Motor_GetRunSnapshot(motorId, g_txSampleBuf, MOTOR_RMS_POINTS, &rmsVal);
        if (snapLen == 0U) {
            SerialSendGraphPoint((const uint8_t *)"GRMS", motorId, 1U, 0U, 0U, 0U);
        } else {
            for (uint16_t i = 0U; i < snapLen; i++) {
                SerialSendGraphPoint((const uint8_t *)"GRMS", motorId, snapLen, i, rmsVal, g_txSampleBuf[i]);
            }
        }
    } else {
        SerialSendNak(Command, Option);
    }
}

int main(void)
{
    SerialInit(&CBuffer);
    MotorInit();
    TIMER1_Init();

    {
        static const uint8_t bootCmd[4]  = {'B', 'O', 'O', 'T'};
        static const uint8_t bootOpt[3]  = {1U, 0U, 0U};
        static const uint8_t bootData[8] = {0};
        SerialSendAck(bootCmd, bootOpt, bootData);
    }
	

    while (1) {
        while (SerialParse(&CBuffer)) {
            handle_command();
        }
    }
}
