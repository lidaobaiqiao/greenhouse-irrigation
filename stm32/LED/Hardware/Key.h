#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"

/*
 * 三个菜单操作键：
 *   KEY_SW   —— PB13 ：切换（菜单下移一项）
 *   KEY_OK   —— PB15 ：确认（进入选中项）
 *   KEY_BACK —— PA9  ：返回（退出到主菜单）
 *
 * 当前引脚分配：
 *   OLED     SCL=PB8，SDA=PB9
 *   KEY_SW   PB13
 *   KEY_OK   PB15
 *   KEY_BACK PA9
 *   电机     A1/A2（保留，本文件不涉及）
 *
 * 按键另一脚接 3.3V（高电平有效），故使用内部下拉、按下判高。
 */
#define KEY_SW_PORT    GPIOB
#define KEY_SW_PIN     GPIO_Pin_13

#define KEY_OK_PORT    GPIOB
#define KEY_OK_PIN     GPIO_Pin_15

#define KEY_BACK_PORT  GPIOA
#define KEY_BACK_PIN   GPIO_Pin_9

/* Key_Scan() 返回的事件（可同时返回多个按键事件） */
#define KEY_NONE        0x00
#define KEY_SW_PRESS    0x01
#define KEY_SW_LONG     0x02
#define KEY_OK_PRESS    0x04
#define KEY_OK_LONG     0x08
#define KEY_BACK_PRESS  0x10
#define KEY_BACK_LONG   0x20

void    Key_Init(void);
uint8_t Key_Scan(void);     /* 非阻塞，内部自带消抖，主循环随时调用 */

#endif
