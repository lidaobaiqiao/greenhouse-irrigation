#include "LED.h"
#include "stm32f10x.h"                  // Device header

void LED_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    LED_Off();                          /* 上电默认熄灭 */
}

/* 注意：以下点亮极性取决于你的电路。
 * 这里假设 LED 低电平点亮（单片机引脚拉低导通）。若你的板子是高电平点亮，
 * 把 On/Off 里的 Set/Reset 互换即可。
 */
void LED_On(void)      { GPIO_ResetBits(GPIOB, GPIO_Pin_0); }
void LED_Off(void)     { GPIO_SetBits(GPIOB, GPIO_Pin_0);   }
void LED_Toggle(void)  { GPIOB->ODR ^= GPIO_Pin_0;          }
