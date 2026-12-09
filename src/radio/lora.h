#pragma once
#include <stdint.h>
#include "protocol.h"

#define MAX_PEERS        10
#define PEER_TIMEOUT_MS  10000

struct PeerInfo {
    uint32_t id;
    RemoteState state;
    uint32_t last_seen_ms;
    bool     alarm;
};

struct LinkStatus {
    bool ready;
    int peers_online;
    bool any_alarm;
};

bool lora_init();
void lora_update();
const LinkStatus& lora_status();
const PeerInfo* lora_get_peers(int& count);
