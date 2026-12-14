#include "Communication.h"
#include "Stm32Link.h"
#include "LinkProtocol.h"

static LinkParser Parser;
static uint32_t LastByte;
static uint32_t LastQuery;
static uint32_t LastSend;
static uint32_t LastStatus;
static uint8_t NextSeq;
static uint8_t PendingSeq;
static uint8_t Retries;
static bool Pending;
static bool Online;
static uint8_t MotorState;
static uint16_t MotorSteps;

static bool SendQuery(uint8_t seq)
{
    uint8_t frame[LINK_FRAME_SIZE];
    uint8_t size = Link_Encode(frame, LINK_QUERY, seq, nullptr, 0);
    return Stm32Link_SendBytes(frame, size);
}

static void HandleFrame(void)
{
    const uint8_t *frame = Parser.bytes;
    if (frame[3] == LINK_ACK && frame[2] == 2 && Pending &&
        frame[4] == PendingSeq && frame[5] == PendingSeq) {
        Pending = false;
        if (Serial) Serial.printf("STM32 ACK seq=%u result=%u\n", frame[5], frame[6]);
        if (Serial && frame[6] != 0) Serial.printf("STM32 rejected query: %u\n", frame[6]);
    }
    if (frame[3] == LINK_MOTOR_STATUS && frame[2] == 3 && frame[5] <= 2) {
        uint16_t steps = ((uint16_t)frame[6] << 8) | frame[7];
        LastStatus = millis();
        MotorState = frame[5];
        MotorSteps = steps;
        Online = true;
        if (Serial) {
            const char *state = frame[5] == 1 ? "RUNNING" : frame[5] == 2 ? "PAUSED" : "STOPPED";
            Serial.printf("STM32 ONLINE motor=%s steps=%u\n", state, steps);
        }
    }
}

void Communication_Init(void)
{
    Stm32Link_Init();
    Serial.begin(115200);
    Parser.used = 0;
    NextSeq = 0;
    Pending = Online = false;
    MotorState = 0;
    MotorSteps = 0;
    LastByte = LastSend = LastStatus = millis();
    LastQuery = millis() - 2000u;
}

bool Communication_IsOnline(void)
{
    return Online && millis() - LastStatus < LINK_LOST_MS;
}

uint8_t Communication_GetMotorState(void)
{
    return MotorState;
}

uint16_t Communication_GetMotorSteps(void)
{
    return MotorSteps;
}

void Communication_Task(void)
{
    uint32_t now = millis();
    uint8_t value;
    uint8_t budget = 64;

    if (Parser.used && now - LastByte >= LINK_RX_TIMEOUT) Parser.used = 0;
    while (budget-- && Stm32Link_ReadByte(&value)) {
        LastByte = now;
        if (Link_Feed(&Parser, value)) HandleFrame();
    }
    // 接收处理会更新LastStatus，重新取时间，避免无符号相减误判失联。
    now = millis();
    if (Pending && now - LastSend >= 500u) {
        if (Retries < 3) {
            if (SendQuery(PendingSeq)) { Retries++; LastSend = now; }
        } else {
            Pending = false;
            if (Serial) Serial.println("STM32 QUERY TIMEOUT (no ACK)");
        }
    }
    if (!Pending && now - LastQuery >= 2000u) {
        if (SendQuery(NextSeq)) {
            PendingSeq = NextSeq++;
            Pending = true;
            Retries = 0;
            LastSend = LastQuery = now;
        }
    }
    if (Online && now - LastStatus >= LINK_LOST_MS) {
        Online = false;
        if (Serial) Serial.println("STM32 LINK LOST");
    }
}
