#include "stm32f10x.h"                  // Device header

/* 光敏传感器模块：VCC/GND/D0，D0 数字输出接 PA10 */
void Lightsenser_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;    /* 上拉输入 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

uint8_t LightGet(void)
{
    return GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_10);
}
