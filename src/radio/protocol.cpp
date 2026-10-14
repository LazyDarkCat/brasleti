#include "protocol.h"

bool encode_packet(const RadioPacket& p, uint8_t* buf) {
    buf[0] = p.magic;
    buf[1] = uint8_t(p.type);
    buf[2] =  p.sender_id        & 0xFF;
    buf[3] = (p.sender_id >> 8)  & 0xFF;
    buf[4] = (p.sender_id >> 16) & 0xFF;
    buf[5] = (p.sender_id >> 24) & 0xFF;
    buf[6] = p.state;
    return true;
}

bool decode_packet(const uint8_t* buf, size_t len, RadioPacket& p) {
    if (len != RADIO_PACKET_SIZE) return false;
    if (buf[0] != RADIO_MAGIC) return false;
    if (buf[1] < 1 || buf[1] > 3) return false;
    if (buf[6] > 3) return false;

    p.magic     = buf[0];
    p.type      = MessageType(buf[1]);   // ← приведение uint8_t → enum
    p.sender_id = (uint32_t)buf[2]
                | ((uint32_t)buf[3] << 8)
                | ((uint32_t)buf[4] << 16)
                | ((uint32_t)buf[5] << 24);
    p.state     = buf[6];
    return true;
}