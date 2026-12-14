#ifndef STM32_LINK_H
#define STM32_LINK_H

#include <Arduino.h>

void Stm32Link_Init(void);
// 有字节时读取并返回true；没有数据立即返回false，不等待。
bool Stm32Link_ReadByte(uint8_t *value);
// 发送缓冲区有空间时发送，成功返回true；否则由调用方稍后重试。
bool Stm32Link_SendByte(uint8_t value);
bool Stm32Link_SendBytes(const uint8_t *data, uint8_t count);

#endif
