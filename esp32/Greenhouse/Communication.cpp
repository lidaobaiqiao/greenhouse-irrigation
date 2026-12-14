#include "Communication.h"
#include "Stm32Link.h"
#include "LinkProtocol.h"
#include <esp_random.h>

static LinkParser Parser;
static uint32_t Session;
static uint32_t LastByte, LastQuery, LastSend, LastStatus, QueuedAt;
static uint8_t NextSeq, PendingSeq, PendingKind, Retries;
static uint8_t PendingPayload[5], PendingLength;
static bool Pending, Sent, Ready, Online;
static uint8_t MotorState;
static uint16_t MotorSteps;
static uint8_t CommandState, CommandResult;
static uint32_t CommandId;

static bool SendPending(void)
{
    uint8_t frame[LINK_FRAME_SIZE];
    uint8_t size = Link_Encode(frame, PendingKind, PendingSeq, PendingPayload, PendingLength);
    return Stm32Link_SendBytes(frame, size);
}

static void QueueRequest(uint8_t kind, const uint8_t *payload, uint8_t length)
{
    PendingKind = kind;
    PendingSeq = NextSeq++;
    PendingLength = length;
    for (uint8_t i = 0; i < length; i++) PendingPayload[i] = payload[i];
    Pending = true;
    Sent = false;
    Retries = 0;
    QueuedAt = millis();
}

static void FailPending(void)
{
    if (PendingKind == LINK_MOTOR_ACTION) {
        CommandState = COMMAND_UNKNOWN;
        if (Serial) Serial.printf("CONTROL UNCONFIRMED request=%lu seq=%u\n", (unsigned long)CommandId, PendingSeq);
    }
    if (PendingKind == LINK_HELLO) Ready = false;
    Pending = false;
}

static void HandleFrame(void)
{
    const uint8_t *frame = Parser.bytes;
    if (frame[3] == LINK_ACK && frame[2] == 6 && Pending &&
        frame[4] == PendingSeq && frame[5] == PendingSeq &&
        Link_ReadSession(frame + 7) == Session) {
        uint8_t result = frame[6];
        if (PendingKind == LINK_HELLO) Ready = result == RESULT_OK;
        if (PendingKind == LINK_MOTOR_ACTION) {
            CommandResult = result;
            CommandState = result == RESULT_OK ? COMMAND_ACCEPTED : COMMAND_REJECTED;
            if (Serial) Serial.printf("CONTROL ACK request=%lu seq=%u result=%u\n",
                                      (unsigned long)CommandId, PendingSeq, result);
        } else if (Serial) Serial.printf("STM32 ACK kind=%u seq=%u result=%u\n", PendingKind, PendingSeq, result);
        Pending = false;
    }
    if (frame[3] == LINK_MOTOR_STATUS && frame[2] == 7 && frame[5] <= 2) {
        if (Link_ReadSession(frame + 8) != Session) {
            /* STM32重启后先重新握手，不能把未确认的旧动作跨重启重放。 */
            Ready = Online = false;
            if (Pending && PendingKind != LINK_HELLO) FailPending();
            return;
        }
        LastStatus = millis();
        MotorState = frame[5];
        MotorSteps = ((uint16_t)frame[6] << 8) | frame[7];
        Online = Ready = true;
        if (Serial) Serial.printf("STM32 ONLINE motor=%u steps=%u\n", MotorState, MotorSteps);
    }
}

void Communication_Init(void)
{
    Stm32Link_Init();
    Serial.begin(115200);
    Session = esp_random();
    if (Session == 0) Session = 1;
    Parser.used = NextSeq = MotorState = 0;
    MotorSteps = 0;
    Pending = Sent = Ready = Online = false;
    CommandState = COMMAND_NONE;
    CommandResult = 255;
    CommandId = 0;
    LastByte = LastSend = LastStatus = millis();
    LastQuery = millis() - 2000u;
}

bool Communication_IsOnline(void)
{
    return Online && millis() - LastStatus < LINK_LOST_MS;
}

bool Communication_CanControl(void)
{
    return Ready && Communication_IsOnline();
}

uint8_t Communication_GetMotorState(void) { return MotorState; }
uint16_t Communication_GetMotorSteps(void) { return MotorSteps; }
uint8_t Communication_GetCommandState(void) { return CommandState; }
uint8_t Communication_GetCommandResult(void) { return CommandResult; }
uint32_t Communication_GetCommandId(void) { return CommandId; }

uint8_t Communication_RequestAction(uint8_t action, uint32_t requestId)
{
    uint8_t payload[5];
    if (!Communication_CanControl()) return RESULT_SESSION;
    if (action < ACTION_FORWARD || action > ACTION_STOP) return RESULT_UNSUPPORTED;
    if (Pending && PendingKind == LINK_MOTOR_ACTION && action != ACTION_STOP) return RESULT_BUSY;
    /* 停止优先于旧动作重发；被取代的请求不再发送。 */
    Link_WriteSession(payload, Session);
    payload[4] = action;
    QueueRequest(LINK_MOTOR_ACTION, payload, 5);
    CommandId = requestId;
    CommandState = COMMAND_WAITING;
    CommandResult = 255;
    if (Serial) Serial.printf("CONTROL QUEUED request=%lu seq=%u action=%u\n",
                              (unsigned long)requestId, PendingSeq, action);
    return RESULT_OK;
}

void Communication_Task(void)
{
    uint32_t now = millis();
    uint8_t value, budget = 64;
    if (Parser.used && now - LastByte >= LINK_RX_TIMEOUT) Parser.used = 0;
    while (budget-- && Stm32Link_ReadByte(&value)) {
        LastByte = now;
        if (Link_Feed(&Parser, value)) HandleFrame();
    }
    now = millis();
    if (Online && now - LastStatus >= LINK_LOST_MS) {
        Online = Ready = false;
        if (Pending && PendingKind == LINK_MOTOR_ACTION) FailPending();
        if (Serial) Serial.println("STM32 LINK LOST");
    }
    if (Pending) {
        if (!Sent) {
            if (SendPending()) { Sent = true; LastSend = now; }
            else if (now - QueuedAt >= 2000u) FailPending();
        } else if (now - LastSend >= 500u) {
            if (Retries < 3) {
                if (SendPending()) { Retries++; LastSend = now; }
                else if (now - LastSend >= 2000u) FailPending();
            } else FailPending();
        }
    }
    if (!Pending && !Ready && now - LastQuery >= 500u) {
        uint8_t payload[4];
        Link_WriteSession(payload, Session);
        QueueRequest(LINK_HELLO, payload, 4);
        LastQuery = now;
    } else if (!Pending && Ready && now - LastQuery >= 2000u) {
        QueueRequest(LINK_QUERY, nullptr, 0);
        LastQuery = now;
    }
}
