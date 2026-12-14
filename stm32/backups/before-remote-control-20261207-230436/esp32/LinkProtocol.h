#ifndef LINK_PROTOCOL_H
#define LINK_PROTOCOL_H
#include <stdint.h>

/* V1: AA 55 LEN CMD SEQ PAYLOAD CRCL CRCH。
 * LEN为负载长度，CRC16/CCITT-FALSE覆盖LEN至PAYLOAD。
 * 两端此文件必须保持一致。当前只实现查询，不接受电机动作指令。
 */
#define LINK_QUERY        0x13u
#define LINK_ACK          0x81u
#define LINK_MOTOR_STATUS 0x83u
#define LINK_MAX_PAYLOAD  32u
#define LINK_FRAME_SIZE   39u
#define LINK_RX_TIMEOUT   100u
#define LINK_LOST_MS      10000u

typedef struct {
    uint8_t bytes[LINK_FRAME_SIZE];
    uint8_t used;
} LinkParser;

static uint16_t Link_Crc(const uint8_t *bytes, uint8_t count)
{
    uint16_t crc = 0xFFFFu;
    uint8_t i;
    while (count--) {
        crc ^= (uint16_t)*bytes++ << 8;
        for (i = 0; i < 8; i++)
            crc = (uint16_t)((crc & 0x8000u) ? (crc << 1) ^ 0x1021u : crc << 1);
    }
    return crc;
}

static uint8_t Link_Encode(uint8_t *out, uint8_t command, uint8_t seq,
                           const uint8_t *payload, uint8_t length)
{
    uint8_t i;
    uint16_t crc;
    if (length > LINK_MAX_PAYLOAD) return 0;
    out[0] = 0xAA; out[1] = 0x55; out[2] = length;
    out[3] = command; out[4] = seq;
    for (i = 0; i < length; i++) out[5 + i] = payload[i];
    crc = Link_Crc(out + 2, (uint8_t)(length + 3));
    out[5 + length] = (uint8_t)crc;
    out[6 + length] = (uint8_t)(crc >> 8);
    return (uint8_t)(length + 7);
}

/* 返回1时bytes中保留完整帧，调用者立即处理；下一字节从新帧开始。 */
static uint8_t Link_Feed(LinkParser *parser, uint8_t value)
{
    uint8_t length;
    uint16_t crc;
    if (parser->used == 0) {
        if (value == 0xAA) parser->bytes[parser->used++] = value;
        return 0;
    }
    if (parser->used == 1 && value != 0x55) {
        parser->used = value == 0xAA ? 1 : 0;
        return 0;
    }
    if (parser->used == 2 && value > LINK_MAX_PAYLOAD) {
        parser->used = value == 0xAA ? 1 : 0;
        return 0;
    }
    parser->bytes[parser->used++] = value;
    if (parser->used < 3) return 0;
    length = parser->bytes[2];
    if (parser->used < length + 7u) return 0;
    parser->used = 0;
    crc = Link_Crc(parser->bytes + 2, (uint8_t)(length + 3));
    if (parser->bytes[5 + length] == (uint8_t)crc &&
        parser->bytes[6 + length] == (uint8_t)(crc >> 8)) return 1;
    if (value == 0xAA) { parser->bytes[0] = 0xAA; parser->used = 1; }
    return 0;
}
#endif
