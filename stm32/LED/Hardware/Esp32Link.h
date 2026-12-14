#ifndef ESP32_LINK_H
#define ESP32_LINK_H

#include "stm32f10x.h"

void Esp32Link_Init(void);
/* 返回1表示成功，返回0表示暂无数据或发送寄存器忙；不阻塞。 */
uint8_t Esp32Link_ReadByte(uint8_t *value);
uint8_t Esp32Link_SendByte(uint8_t value);
/* 软件缓冲溢出或串口错误会破坏帧，由协议层据此丢弃当前帧。 */
uint8_t Esp32Link_TakeRxError(void);

uint8_t Esp32Link_SendBytes(const uint8_t *data, uint8_t count);
void Esp32Link_DiscardRx(void);
#endif
