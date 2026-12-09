#include "lora.h"
#include "config.h"
#include <RadioLib.h>
#include <SPI.h>
#include <Arduino.h>

namespace {
SX1262 radio = new Module(PIN_LORA_CS, PIN_LORA_DIO1,
                          PIN_LORA_RST, PIN_LORA_BUSY);

PeerInfo  peers[MAX_PEERS];
int       peer_count = 0;
LinkStatus status = {};
volatile bool received_flag = false;

void IRAM_ATTR on_receive() { received_flag = true; }

PeerInfo* find_or_add(uint32_t id) {
    for (int i = 0; i < peer_count; i++)
        if (peers[i].id == id) return &peers[i];

    if (peer_count >= MAX_PEERS) return nullptr;

    PeerInfo* p = &peers[peer_count++];
    p->id           = id;
    p->state        = RemoteState::DRY;
    p->last_seen_ms = 0;
    p->alarm        = false;
    return p;
}
}

bool lora_init() {
    SPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_CS);

    const int err = radio.begin(LORA_FREQUENCY_MHZ, 125.0, 7, 5,
                                RADIOLIB_SX126X_SYNC_WORD_PRIVATE,
                                LORA_POWER_DBM, 8, 1.8, false);
    if (err != RADIOLIB_ERR_NONE) {
        Serial.printf("LoRa init failed: %d\n", err);
        status.ready = false;
        return false;
    }

    radio.setDio2AsRfSwitch(true);
    radio.setPacketReceivedAction(on_receive);
    const int rx_error = radio.startReceive();
    if (rx_error != RADIOLIB_ERR_NONE) {
        Serial.printf("LoRa receive failed: %d\n", rx_error);
        return false;
    }

    status.ready = true;
    Serial.println("LoRa OK");
    return true;
}

void lora_update() {
    const uint32_t now = millis();

    if (received_flag) {
        received_flag = false;

        uint8_t buf[RADIO_PACKET_SIZE];
        const size_t len = radio.getPacketLength();

        if (radio.readData(buf, sizeof(buf)) == RADIOLIB_ERR_NONE) {
            RadioPacket p;
            if (decode_packet(buf, len, p)) {
                PeerInfo* peer = find_or_add(p.sender_id);
                if (peer) {
                    peer->last_seen_ms = now;
                    peer->state        = p.state;
                    peer->alarm        = (p.type == MessageType::ALARM);
                }
            }
        }
        radio.startReceive();
    }

    status.peers_online = 0;
    status.any_alarm = false;
    for (int i = 0; i < peer_count; ++i) {
        if (now - peers[i].last_seen_ms < PEER_TIMEOUT_MS) {
            ++status.peers_online;
            status.any_alarm |= peers[i].alarm;
        }
    }
}

const LinkStatus& lora_status() { return status; }

const PeerInfo* lora_get_peers(int& count) {
    count = peer_count;
    return peers;
}
