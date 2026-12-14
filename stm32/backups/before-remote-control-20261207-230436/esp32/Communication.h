#ifndef COMMUNICATION_H
#define COMMUNICATION_H
#include <stdint.h>

void Communication_Init(void);
void Communication_Task(void);
bool Communication_IsOnline(void);
uint8_t Communication_GetMotorState(void);
uint16_t Communication_GetMotorSteps(void);

#endif
