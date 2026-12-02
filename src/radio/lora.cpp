#include "lora.h"
#include "../config.h"
#include "protocol.h"
#include <Arduino.h>
#include <RadioLib.h>
#include <SPI.h>
#include <esp_system.h>

namespace {
SX1262 radio = new Module(PIN_LORA_CS, PIN_LORA_DIO1,
                          PIN_LORA_RST, PIN_LORA_BUSY);

PeerInfo  peers[MAX_PEERS];
int       peer_count = 0;
LinkStatus status = {};
uint32_t  last_send_ms = 0;
volatile bool received_flag = false;

void IRAM_ATTR on_receive() { received_flag = true; }

PeerInfo* find_or_add(uint32_t id) {
    for (int i = 0; i < peer_count; i++)
        if (peers[i].id == id) return &peers[i];

    if (peer_count >= MAX_PEERS) return nullptr;

    PeerInfo* p = &peers[peer_count++];
    p->id           = id;
    p->state        = State::DRY;
    p->last_seen_ms = 0;
    p->alarm        = false;
    return p;
}
}

bool lora_init() {
    SPI.begin(PIN_LORA_SCK, PIN_LORA_MISO, PIN_LORA_MOSI, PIN_LORA_CS);

    // Уникальный ID из MAC
    const uint64_t mac = ESP.getEfuseMac();
    status.self_id = uint32_t(mac ^ (mac >> 32));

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
    radio.startReceive();

    status.ready = true;
    Serial.printf("LoRa OK, self_id=%08lX\n", (unsigned long)status.self_id);
    return true;
}

void lora_update(State my_state) {
    const uint32_t now = millis();

    // ---- 1. Отправка раз в секунду + jitter 0..300 мс ----
    if (status.ready && (now - last_send_ms) >= (1000 + esp_random() % 300)) {
        last_send_ms = now;

        RadioPacket p;
        p.magic     = RADIO_MAGIC;
        p.sender_id = status.self_id;
        p.state     = uint8_t(my_state);
        p.type      = (my_state == State::WET_DANGER ||
                       my_state == State::MANUAL_ALARM)
                      ? MessageType::ALARM : MessageType::STATUS;

        uint8_t buf[RADIO_PACKET_SIZE];
        encode_packet(p, buf);
        radio.transmit(buf, sizeof(buf));
        radio.startReceive();
    }

    // ---- 2. Приём ----
    if (received_flag) {
        received_flag = false;

        uint8_t buf[RADIO_PACKET_SIZE];
        const size_t len = radio.getPacketLength();

        if (radio.readData(buf, sizeof(buf)) == RADIOLIB_ERR_NONE) {
            RadioPacket p;
            if (decode_packet(buf, len, p) && p.sender_id != status.self_id) {
                PeerInfo* peer = find_or_add(p.sender_id);
                if (peer) {
                    peer->last_seen_ms = now;
                    peer->state        = State(p.state);
                    peer->alarm        = (p.type == MessageType::ALARM);
                }
                status.rssi = radio.getRSSI();
                status.snr  = radio.getSNR();
            }
        }
        radio.startReceive();
    }

    // ---- 3. Пересчёт статистики ----
    int online = 0, total = 0;
    bool any_alarm = false;
    uint32_t alarm_from = 0;

    for (int i = 0; i < peer_count; i++) {
        total++;
        const bool is_online = (now - peers[i].last_seen_ms) < PEER_TIMEOUT_MS;
        if (is_online) online++;
        if (is_online && peers[i].alarm && !any_alarm) {
            any_alarm = true;
            alarm_from = peers[i].id;
        }
    }
    status.peers_online = online;
    status.peers_total  = total;
    status.any_alarm    = any_alarm;
    status.alarm_from   = alarm_from;
}

const LinkStatus& lora_status() { return status; }

const PeerInfo* lora_get_peers(int& count) {
    count = peer_count;
    return peers;
}