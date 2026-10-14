#pragma once
#include <stdint.h>
#include "protocol.h"
#include "../logic/logic.h"

#define MAX_PEERS        10
#define PEER_TIMEOUT_MS  5000

struct PeerInfo {
    uint32_t id;
    State    state;
    uint32_t last_seen_ms;
    bool     alarm;
};

struct LinkStatus {
    bool     ready;          // радио инициализировано
    uint32_t self_id;        // наш ID (из MAC)
    int      peers_online;   // сколько пиров сейчас на связи
    int      peers_total;    // сколько пиров знаем
    bool     any_alarm;      // у кого-то тревога
    uint32_t alarm_from;     // ID того, у кого тревога
    float    rssi;
    float    snr;
};

bool lora_init();
void lora_update(State my_state);
const LinkStatus& lora_status();
const PeerInfo* lora_get_peers(int& count);