#include "Communication.h"
#include "Esp32Link.h"
#include "LinkProtocol.h"
#include "Motor.h"
#include "Timer.h"

static LinkParser Parser;
static uint8_t SeenPeer;
static uint32_t LastRx;
static uint32_t LastByte;
static uint32_t LastReport;
static uint32_t RxCount;
static uint8_t ReportSeq;

static void SendStatus(uint8_t seq)
{
    uint8_t frame[LINK_FRAME_SIZE];
    uint8_t payload[3];
    uint16_t steps = Motor_GetSteps();
    payload[0] = Motor_GetState();
    payload[1] = (uint8_t)(steps >> 8);
    payload[2] = (uint8_t)steps;
    Esp32Link_SendBytes(frame, Link_Encode(frame, LINK_MOTOR_STATUS, seq, payload, 3));
}

static void HandleFrame(void)
{
    uint8_t frame[LINK_FRAME_SIZE];
    uint8_t ack[2];
    uint8_t command = Parser.bytes[3];
    uint8_t seq = Parser.bytes[4];

    /* 只对实际支持的查询计为有效对端，不执行任何电机命令。 */
    ack[0] = seq;
    ack[1] = command != LINK_QUERY ? 1u : (Parser.bytes[2] != 0 ? 2u : 0u);
    if (command == LINK_ACK || command == LINK_MOTOR_STATUS) return;
    Esp32Link_SendBytes(frame, Link_Encode(frame, LINK_ACK, seq, ack, 2));
    if (ack[1] == 0) {
        SeenPeer = 1;
        LastRx = Timer_GetTick();
        RxCount++;
        SendStatus(seq);
    }
}

void Communication_Init(void)
{
    Esp32Link_Init();
    Parser.used = 0;
    SeenPeer = 0;
    RxCount = 0;
    ReportSeq = 0;
    LastRx = LastByte = LastReport = Timer_GetTick();
}

void Communication_Task(void)
{
    uint8_t value;
    uint8_t budget = 64;
    uint32_t now = Timer_GetTick();

    if (Esp32Link_TakeRxError()) {
        Parser.used = 0;
        Esp32Link_DiscardRx();
    }
    if (Parser.used && now - LastByte >= LINK_RX_TIMEOUT) Parser.used = 0;
    while (budget-- && Esp32Link_ReadByte(&value)) {
        LastByte = now;
        if (Link_Feed(&Parser, value)) HandleFrame();
    }
    if (now - LastReport >= 1000u) {
        LastReport = now;
        SendStatus(ReportSeq++);
    }
}

uint8_t Communication_IsOnline(void)
{
    return SeenPeer && Timer_GetTick() - LastRx < LINK_LOST_MS;
}

uint32_t Communication_GetRxCount(void)
{
    return RxCount;
}
