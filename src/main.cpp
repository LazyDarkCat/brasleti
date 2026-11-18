#ifndef SHIP_STATION
#include <Arduino.h>
#include <Wire.h>

#include "config.h"
#include "sensors/mpu.h"
#include "sensors/mpu_buffer.h"
#include "sensors/mpu_filter.h"
#include "sensors/water.h"
#include "sensors/pulse.h"
#include "ui/button.h"
#include "indicators/led.h"
#include "indicators/vibro.h"
#include "logic/logic.h"
#include "radio/lora.h"

#ifdef BRACELET_RECEIVER
// Bare Heltec: no external sensor, button, LED or motor access.
void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n=== LORA RECEIVER (NO SENSORS) ===");
    if (!lora_init()) Serial.println("RADIO INIT FAILED - check hardware and restart");
}

void loop() {
    // Send a neutral status so the other bracelet also sees this node online.
    lora_update(State::DRY);
    const auto &link = lora_status();
    static uint32_t lastLog = 0;
    static int previousOnline = -1;
    static bool previousAlarm = false;
    static uint32_t previousSource = 0;
    const uint32_t now = millis();
    if (now - lastLog >= 2000 || previousOnline != link.peers_online ||
        previousAlarm != link.any_alarm || previousSource != link.alarm_from) {
        lastLog = now;
        previousOnline = link.peers_online;
        previousAlarm = link.any_alarm;
        previousSource = link.alarm_from;
        const char *message = !link.ready ? "RADIO_ERROR" :
            link.peers_online == 0 ? "NO_LINK (alarm status unknown)" :
            link.any_alarm ? "REMOTE_ALARM" : "ONLINE (no current remote alarm)";
        Serial.printf("[%lu ms] %s | Peers %d/%d | Any Alarm: %d\n",
            (unsigned long)now, message, link.peers_online,
            link.peers_total, link.any_alarm);
        int count = 0;
        const PeerInfo *peers = lora_get_peers(count);
        for (int i = 0; i < count; ++i) {
            const uint32_t age = now - peers[i].last_seen_ms;
            Serial.printf("  ID=%08lX %s last_state=%s last_alarm=%d age_ms=%lu\n",
                (unsigned long)peers[i].id,
                age < PEER_TIMEOUT_MS ? "ONLINE" : "OFFLINE",
                state_name(peers[i].state), peers[i].alarm, (unsigned long)age);
        }
    }
    delay(10);
}
#else

static MovementInfo movement = {};
static PulseData pulse = {};
static uint32_t last_log_ms = 0;

// Таймеры для разгрузки I2C
static uint32_t last_mpu_ms = 0;
static uint32_t last_pulse_ms = 0;

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n=== BRACELET START ===");

    if (!mpu_init()) Serial.println("MPU INIT FAILED");
    if (!lora_init()) Serial.println("LORA FAILED");
    if (!pulse_init()) Serial.println("PULSE INIT FAILED");
    
    buffer_init();
    water_init();
    button_init();
    led_init();
    vibro_init();

    Serial.println("=== READY ===");
}

void loop() {
    const uint32_t now = millis();

    // 1. КНОПКА
    button_update();

    // 2. ЛОГИКА (вычисляем состояние на основе предыдущих данных)
    // ВАЖНО: compute_state вызывается здесь, чтобы мы знали текущее состояние
    WaterData water = water_read();
    
    // ТЕСТОВАЯ ОБМАНКА (не забудь убрать для реального теста)
    water.is_salt = true;   
    pulse.is_worn = true;   

    State state = compute_state(
        water, 
        movement, 
        pulse, 
        button_alarm(),
        button_hold_cancel() 
    );

    // Если тревога была, а теперь стала безопасной — очищаем буфер!
    static State prev_state = State::DRY;
    if ((prev_state == State::WET_DANGER || prev_state == State::MANUAL_ALARM) && 
        (state == State::DRY || state == State::WET_SAFE)) {
        buffer_init(); // Стираем данные, накопленные во время вибрации мотора
        movement = {}; // Сбрасываем паттерн в IDLE
    }
    prev_state = state;

    // 3. MPU (Читаем ТОЛЬКО если тревога НЕ активна)
    bool is_alarm_active = (state == State::WET_DANGER || state == State::MANUAL_ALARM);
    
    static uint32_t last_mpu_ms = 0;
    if (!is_alarm_active && (now - last_mpu_ms >= 50)) {
        last_mpu_ms = now;
        movement = filter_update();
    }

    // 4. ПУЛЬС (раз в 500 мс)
    static uint32_t last_pulse_ms = 0;
    if (now - last_pulse_ms >= 500) {
        last_pulse_ms = now;
        pulse = pulse_read();
    }

    // 5. ДЕЙСТВИЯ
    lora_update(state);
    led_update(state);
    vibro_update(state);

    // 6. ЛОГИ
    if (now - last_log_ms >= 2000) {
        last_log_ms = now;

        const char* water_str = !water.state ? "DRY" : (water.is_salt ? "SALT" : "FRESH");
        
        const char* pat_str = "UNKNOWN";
        if (is_alarm_active) {
            pat_str = "SKIP(ALARM)"; // Показываем, что мы забили на чтение
        } else {
            switch(movement.pattern) {
                case PATTERN_IDLE:          pat_str = "IDLE"; break;
                case PATTERN_SWIMMING:      pat_str = "SWIM"; break;
                case PATTERN_DROWNING:      pat_str = "DROWN"; break;
            }
        }
        
        Serial.println("--------------------------------------------------");
        Serial.printf("STATE : %-11s | WATER: %-5s (%d) | WORN: %d\n", 
                      state_name(state), water_str, water.raw, pulse.is_worn);
                      
        // В блоке вывода логов, замени старую строчку SENSORS на эту:
        Serial.printf("SENSORS: PAT:%s n=%d | BTN:%d\n", 
                      pat_str, movement.samples, button_alarm());
        
        // Вот эти цифры нам нужны для калибровки:
        Serial.printf("METRICS: std_a=%.2f | mean_g=%.0f\n", 
                      movement.std_accel, movement.mean_gyro);
                      
        Serial.printf("RADIO : Peers %d/%d | Any Alarm: %d\n", 
                      lora_status().peers_online, lora_status().peers_total, lora_status().any_alarm);
    }

    vTaskDelay(10);
}

#endif // BRACELET_RECEIVER

#endif // SHIP_STATION
