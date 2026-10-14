#pragma once
#include <stdint.h>
#include <stddef.h>

enum class MessageType : uint8_t {
    STATUS = 1,
    ALARM  = 2,
    CLEAR  = 3
};

struct __attribute__((packed)) RadioPacket {
    uint8_t     magic;
    MessageType type;
    uint32_t    sender_id;
    uint8_t     state;
};

constexpr size_t  RADIO_PACKET_SIZE = sizeof(RadioPacket);
constexpr uint8_t RADIO_MAGIC       = 0xB7;

bool encode_packet(const RadioPacket& p, uint8_t* buf);
bool decode_packet(const uint8_t* buf, size_t len, RadioPacket& p);