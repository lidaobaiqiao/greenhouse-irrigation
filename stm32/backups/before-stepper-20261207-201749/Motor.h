#ifndef MOTOR_H
#define MOTOR_H
#include "stm32f10x.h"
void Motor_Init(void);
void Motor_Task(void);
void Motor_Stop(void);
void Motor_Pause(void);
uint8_t Motor_Start(uint8_t opening);
uint8_t Motor_Resume(void);
#endif
