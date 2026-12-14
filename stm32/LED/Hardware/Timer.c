#include "Timer.h"

/* volatile：中断里改、主循环里读，必须声明 volatile 防止编译器优化掉 */
static volatile uint32_t s_tick = 0;

void Timer_Init(void)
{
    /* SystemCoreClock = 72MHz，除以 1000 得到 1ms 的重装载值。
     * SysTick_Config 会自动完成：设置 LOAD、清零 VAL、使能 SysTick 并打开中断。
     */
    SysTick_Config(SystemCoreClock / 1000);
}

void Timer_Tick(void)
{
    s_tick++;
}

uint32_t Timer_GetTick(void)
{
    return s_tick;
}
