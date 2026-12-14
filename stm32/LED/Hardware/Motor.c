#include "Motor.h"
#include "Timer.h"

/* 28BYJ-48 + ULN2003: IN1/IN2/IN3/IN4 -> PA4/PA5/PA6/PA7.
 * 每次测试走2048个半步，约半圈；这不是闸门行程标定值。
 * 每4ms换相一次，主循环无需等待，按键和OLED可以继续工作。
 */
#define MOTOR_STEP_MS     4u
#define MOTOR_TEST_STEPS  2048u
#define MOTOR_PINS (GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7)

/* 八拍半步：A -> AB -> B -> BC -> C -> CD -> D -> DA。 */
static const uint8_t MotorSequence[8] = {1, 3, 2, 6, 4, 12, 8, 9};
static uint8_t MotorState;
static uint8_t MotorOpening;
static uint8_t MotorPhase;
static uint16_t MotorSteps;
static uint32_t MotorStepTick;

static void Motor_Output(uint8_t phase)
{
    uint16_t pins = (uint16_t)(MotorSequence[phase] << 4);

    /* 一次写入四相，避免影响GPIOA上的其他引脚。 */
    GPIOA->BSRR = (uint32_t)pins | ((uint32_t)(MOTOR_PINS & ~pins) << 16);
}

void Motor_Init(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    GPIO_ResetBits(GPIOA, MOTOR_PINS);
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_Pin = MOTOR_PINS;
    GPIO_Init(GPIOA, &gpio);
    MotorPhase = 0;
    MotorOpening = 1;
    MotorSteps = 0;
    Motor_Stop();
}

void Motor_Stop(void)
{
    GPIO_ResetBits(GPIOA, MOTOR_PINS);
    MotorState = MOTOR_STOPPED;
    /* 保留已走步数供屏幕查看，下一次启动时清零。 */
}

uint8_t Motor_Start(uint8_t opening)
{
    if (MotorState == MOTOR_RUNNING) return 0;
    MotorOpening = opening != 0;
    MotorSteps = 0;
    Motor_Output(MotorPhase);
    MotorStepTick = Timer_GetTick();
    MotorState = MOTOR_RUNNING;
    return 1;
}

void Motor_Pause(void)
{
    if (MotorState != MOTOR_RUNNING) return;
    /* 暂停保持当前相通电；停止则切断全部绕组。 */
    MotorState = MOTOR_PAUSED;
}

uint8_t Motor_Resume(void)
{
    if (MotorState != MOTOR_PAUSED) return 0;
    MotorStepTick = Timer_GetTick();
    MotorState = MOTOR_RUNNING;
    return 1;
}

void Motor_Task(void)
{
    uint32_t now = Timer_GetTick();

    if (MotorState != MOTOR_RUNNING) return;
    if (now - MotorStepTick < MOTOR_STEP_MS) return;
    /* 显示刷新拖慢循环时延后下一步，不集中补发。 */
    MotorStepTick = now;
    MotorPhase = (uint8_t)((MotorPhase + (MotorOpening ? 1u : 7u)) & 7u);
    Motor_Output(MotorPhase);
    MotorSteps++;
    if (MotorSteps >= MOTOR_TEST_STEPS) Motor_Stop();
}

uint8_t Motor_GetState(void)
{
    return MotorState;
}

uint16_t Motor_GetSteps(void)
{
    return MotorSteps;
}
