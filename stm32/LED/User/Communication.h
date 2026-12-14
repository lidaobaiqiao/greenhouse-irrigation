#ifndef COMMUNICATION_H
#define COMMUNICATION_H
#include "stm32f10x.h"

void Communication_Init(void);
void Communication_Task(void);
uint8_t Communication_IsOnline(void);
uint32_t Communication_GetRxCount(void);

#endif
