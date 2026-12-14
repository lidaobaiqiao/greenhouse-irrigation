#ifndef MOTOR_H
#define MOTOR_H
#include "stm32f10x.h"
#define MOTOR_STOPPED 0u
#define MOTOR_RUNNING 1u
#define MOTOR_PAUSED  2u
void Motor_Init(void);
void Motor_Task(void);
void Motor_Stop(void);
void Motor_Pause(void);
uint8_t Motor_Start(uint8_t opening);
uint8_t Motor_Resume(void);
uint8_t Motor_GetState(void);
uint16_t Motor_GetSteps(void);
#endif
