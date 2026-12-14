#ifndef __TIMER_H
#define __TIMER_H

#include "stm32f10x.h"

/* 软件时间基准：
 * 用 SysTick 产生 1ms 中断，向上计数一个全局毫秒变量。
 * 所有非阻塞延时都用“记录起始 tick，再比较差值”的方式实现，
 * 这样主循环永远不用死等，能同时处理按键、显示、多个任务。
 */
void     Timer_Init(void);      /* 初始化 SysTick，1ms 中断 */
void     Timer_Tick(void);      /* 供 SysTick_Handler 调用，每次 +1ms */
uint32_t Timer_GetTick(void);   /* 获取上电以来经过的毫秒数 */

#endif
