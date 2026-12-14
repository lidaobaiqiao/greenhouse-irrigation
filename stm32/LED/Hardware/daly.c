#include "stm32f10x.h"

/**
  * @brief  毫秒级延时
  * @param  ms: 要延时的毫秒数
  * @retval 无
  */
void delay_ms(uint32_t ms)
{
    uint32_t temp;
    
    // 假设系统时钟为 72MHz
    // SysTick 是 24 位倒计时定时器，72MHz下，1ms 需要 72000 个时钟周期
    // 72000 远小于 24 位最大值(16777215)，所以非常安全
    while(ms--)
    {
        SysTick->LOAD = 72000 - 1;      // 设置重装载值 (1ms)
        SysTick->VAL = 0x00;            // 清空当前计数值
        SysTick->CTRL = 0x00000005;     // 设置时钟源为系统时钟(72M)，不产生中断，启动SysTick
        
        // 等待计数值倒数到0
        do
        {
            temp = SysTick->CTRL;
        } while((temp & 0x01) && !(temp & (1<<16))); // 当计数器使能且还未倒数到0时，死等
        
        SysTick->CTRL = 0x00;           // 关闭计数器
        SysTick->VAL = 0x00;            // 清空计数器
    }
}

/**
  * @brief  微秒级延时 (附赠)
  * @param  us: 要延时的微秒数
  * @retval 无
  */
void delay_us(uint32_t us)
{
    uint32_t temp;
    
    // 72MHz下，1us 需要 72 个时钟周期
    while(us--)
    {
        SysTick->LOAD = 72 - 1;         // 设置重装载值 (1us)
        SysTick->VAL = 0x00;            // 清空当前计数值
        SysTick->CTRL = 0x00000005;     // 启动SysTick
        
        do
        {
            temp = SysTick->CTRL;
        } while((temp & 0x01) && !(temp & (1<<16)));
        
        SysTick->CTRL = 0x00;
        SysTick->VAL = 0x00;
    }
}
