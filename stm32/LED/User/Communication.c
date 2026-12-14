#include "Communication.h"
#include "Esp32Link.h"
#include "LinkProtocol.h"
#include "Motor.h"
#include "Timer.h"

static LinkParser Parser;
static uint8_t SeenPeer;
static uint32_t LastRx, LastByte, LastReport, RxCount;
static uint32_t Session;
static uint8_t ReportSeq;

/* 最近8个有效请求（包括查询），只保存原结果，重发不会再次调用电机。 */
typedef struct {
    uint8_t valid, seq, command, action, result;
} ReplyRecord;
static ReplyRecord Replies[8];
static uint8_t ReplyNext;

static void SendStatus(uint8_t seq)
{
    uint8_t frame[LINK_FRAME_SIZE];
    uint8_t payload[7];
    uint16_t steps = Motor_GetSteps();
    payload[0] = Motor_GetState();
    payload[1] = (uint8_t)(steps >> 8);
    payload[2] = (uint8_t)steps;
    Link_WriteSession(payload + 3, Session);
    Esp32Link_SendBytes(frame, Link_Encode(frame, LINK_MOTOR_STATUS, seq, payload, 7));
}

static void SendReply(uint8_t seq, uint8_t result)
{
    uint8_t frame[LINK_FRAME_SIZE];
    uint8_t ack[6];
    ack[0] = seq;
    ack[1] = result;
    Link_WriteSession(ack + 2, Session);
    Esp32Link_SendBytes(frame, Link_Encode(frame, LINK_ACK, seq, ack, 6));
    SendStatus(seq);
}

static uint8_t ExecuteAction(uint8_t action)
{
    switch (action) {
        case ACTION_FORWARD: return Motor_Start(1) ? RESULT_OK : RESULT_BUSY;
        case ACTION_REVERSE: return Motor_Start(0) ? RESULT_OK : RESULT_BUSY;
        case ACTION_PAUSE:
            if (Motor_GetState() != MOTOR_RUNNING) return RESULT_STATE;
            Motor_Pause();
            return RESULT_OK;
        case ACTION_RESUME: return Motor_Resume() ? RESULT_OK : RESULT_STATE;
        case ACTION_STOP:
            Motor_Stop();
            return RESULT_OK;
        default: return RESULT_UNSUPPORTED;
    }
}

static void HandleFrame(void)
{
    uint8_t command = Parser.bytes[3];
    uint8_t seq = Parser.bytes[4];
    uint8_t length = Parser.bytes[2];
    const uint8_t *payload = Parser.bytes + 5;
    uint8_t action = 0;
    uint8_t result;
    uint8_t i;
    uint32_t session;

    if (command == LINK_ACK || command == LINK_MOTOR_STATUS) return;
    if (command == LINK_HELLO) {
        if (length != 4 || (session = Link_ReadSession(payload)) == 0) {
            SendReply(seq, RESULT_LENGTH);
            return;
        }
        /* 同一会话的握手重发不能清表，避免随后重发动作被重复执行。 */
        if (Session != session) {
            Session = session;
            for (i = 0; i < 8; i++) Replies[i].valid = 0;
            ReplyNext = 0;
        }
        SeenPeer = 1;
        LastRx = Timer_GetTick();
        SendReply(seq, RESULT_OK);
        return;
    }
    if (command != LINK_QUERY && command != LINK_MOTOR_ACTION) {
        SendReply(seq, RESULT_UNSUPPORTED);
        return;
    }
    if ((command == LINK_QUERY && length != 0) ||
        (command == LINK_MOTOR_ACTION && length != 5)) {
        SendReply(seq, RESULT_LENGTH);
        return;
    }
    if (Session == 0 || (command == LINK_MOTOR_ACTION && Link_ReadSession(payload) != Session)) {
        SendReply(seq, RESULT_SESSION);
        return;
    }
    if (command == LINK_MOTOR_ACTION) action = payload[4];
    SeenPeer = 1;
    LastRx = Timer_GetTick();
    if (command == LINK_QUERY) RxCount++;
    for (i = 0; i < 8; i++) {
        if (Replies[i].valid && Replies[i].seq == seq) {
            result = Replies[i].command == command && Replies[i].action == action ?
                     Replies[i].result : RESULT_SEQUENCE;
            SendReply(seq, result);
            return;
        }
    }
    result = command == LINK_QUERY ? RESULT_OK : ExecuteAction(action);
    Replies[ReplyNext].valid = 1;
    Replies[ReplyNext].seq = seq;
    Replies[ReplyNext].command = command;
    Replies[ReplyNext].action = action;
    Replies[ReplyNext].result = result;
    ReplyNext = (uint8_t)((ReplyNext + 1u) & 7u);
    SendReply(seq, result);
}

void Communication_Init(void)
{
    uint8_t i;
    Esp32Link_Init();
    Parser.used = SeenPeer = ReportSeq = ReplyNext = 0;
    RxCount = Session = 0;
    for (i = 0; i < 8; i++) Replies[i].valid = 0;
    LastRx = LastByte = LastReport = Timer_GetTick();
}

void Communication_Task(void)
{
    uint8_t value;
    uint8_t budget = 64;
    uint32_t now = Timer_GetTick();
    if (Esp32Link_TakeRxError()) { Parser.used = 0; Esp32Link_DiscardRx(); }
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
