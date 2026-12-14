#include "Motor.h"
#include "Timer.h"

#define MOTOR_DUTY_PERCENT 10u
#define MOTOR_PWM_HZ 20000u
#define MOTOR_START_MS 80u

static uint8_t MotorState; /* 0 stopped, 1 running, 2 paused */
static uint8_t MotorOpening;
static uint8_t MotorStarting;
static uint32_t MotorStartTick;

void Motor_Init(void)
{
    GPIO_InitTypeDef gpio;
    TIM_TimeBaseInitTypeDef base;
    TIM_OCInitTypeDef output;
    RCC_ClocksTypeDef clocks;
    uint32_t timer_clock;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    GPIO_ResetBits(GPIOA, GPIO_Pin_6);
    GPIO_ResetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_12);
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    gpio.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_12;
    GPIO_Init(GPIOB, &gpio);
    gpio.GPIO_Pin = GPIO_Pin_6;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOA, &gpio);

    /* PA6 is TIM3 channel 1. Begin with zero output duty. */
    RCC_GetClocksFreq(&clocks);
    timer_clock = clocks.PCLK1_Frequency;
    if (clocks.PCLK1_Frequency != clocks.HCLK_Frequency) timer_clock *= 2u;
    TIM_TimeBaseStructInit(&base);
    base.TIM_Period = (uint16_t)(timer_clock / MOTOR_PWM_HZ - 1u);
    TIM_TimeBaseInit(TIM3, &base);
    TIM_OCStructInit(&output);
    output.TIM_OCMode = TIM_OCMode_PWM1;
    output.TIM_OutputState = TIM_OutputState_Enable;
    output.TIM_Pulse = 0;
    TIM_OC1Init(TIM3, &output);
    TIM_OC1PreloadConfig(TIM3, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM3, ENABLE);
    TIM_Cmd(TIM3, ENABLE);
}

void Motor_Stop(void)
{
    GPIO_ResetBits(GPIOB, GPIO_Pin_12);
    TIM_SetCompare1(TIM3, 0);
    GPIO_ResetBits(GPIOB, GPIO_Pin_0 | GPIO_Pin_1);
    MotorState = 0;
    MotorStarting = 0;
}

uint8_t Motor_Start(uint8_t opening)
{
    if (MotorState == 1) return 0;
    Motor_Stop();
    MotorOpening = opening != 0;
    GPIO_SetBits(GPIOB, MotorOpening ? GPIO_Pin_0 : GPIO_Pin_1);
    TIM_SetCompare1(TIM3, (uint16_t)(TIM3->ARR + 1u));
    MotorStartTick = Timer_GetTick();
    MotorStarting = 1;
    GPIO_SetBits(GPIOB, GPIO_Pin_12);
    MotorState = 1;
    return 1;
}

void Motor_Pause(void)
{
    if (MotorState != 1) return;
    GPIO_ResetBits(GPIOB, GPIO_Pin_12);
    TIM_SetCompare1(TIM3, 0);
    MotorState = 2;
    MotorStarting = 0;
}

uint8_t Motor_Resume(void)
{
    if (MotorState != 2) return 0;
    return Motor_Start(MotorOpening);
}

/* Reduce duty after the starting pulse without blocking keys or the OLED. */
void Motor_Task(void)
{
    if (MotorState == 1 && MotorStarting &&
        Timer_GetTick() - MotorStartTick >= MOTOR_START_MS) {
        TIM_SetCompare1(TIM3, (uint16_t)((TIM3->ARR + 1u) * MOTOR_DUTY_PERCENT / 100u));
        MotorStarting = 0;
    }
}
