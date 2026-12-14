#ifndef COMMUNICATION_H
#define COMMUNICATION_H
#include <stdint.h>

/* 网页命令状态：无操作、等待、STM32确认、STM32拒绝、结果未确认。 */
#define COMMAND_NONE 0u
#define COMMAND_WAITING 1u
#define COMMAND_ACCEPTED 2u
#define COMMAND_REJECTED 3u
#define COMMAND_UNKNOWN 4u

void Communication_Init(void);
void Communication_Task(void);
bool Communication_IsOnline(void);
bool Communication_CanControl(void);
uint8_t Communication_GetMotorState(void);
uint16_t Communication_GetMotorSteps(void);
uint8_t Communication_RequestAction(uint8_t action, uint32_t requestId);
uint8_t Communication_GetCommandState(void);
uint8_t Communication_GetCommandResult(void);
uint32_t Communication_GetCommandId(void);
#endif
