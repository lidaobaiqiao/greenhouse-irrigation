#ifndef __daly_H
#define __daly_H

#include "stm32f10x.h"  // 必须包含这个，因为里面定义了 uint32_t

void delay_ms(uint32_t ms);  // 末尾加上分号
void delay_us(uint32_t us);  // 末尾加上分号

#endif
