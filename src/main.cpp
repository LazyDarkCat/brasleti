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

static MovementInfo movement = {};
static uint32_t last_log_ms = 0;
static bool pulse_ready = false;
static bool previous_contact = false;

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n=== BRACELET START ===");

    if (!mpu_init()) {
        Serial.println("MPU INIT FAILED (продолжаем без него)");
    } else {
        Serial.println("MPU OK");
    }
    buffer_init();

    if (!lora_init()) Serial.println("LORA FAILED");

    water_init();
    Serial.println("WATER OK");

    button_init();
    Serial.println("BUTTON OK");

    led_init();
    vibro_init();
    Serial.println("LED + VIBRO OK");

    pulse_ready = pulse_init();
    Serial.println(pulse_ready ? "PULSE OK" : "PULSE INIT FAILED");

    Serial.println("=== READY ===");
    Serial.println("Send m in Serial Monitor to mark the moment you touch/remove your finger.");
}

void loop() {
    const uint32_t now = millis();

    // filter_update() сам читает MPU и наполняет буфер.
    movement = filter_update();
    const PulseData pulse = pulse_ready ? pulse_read() : PulseData{};
    // Manual marker also works when the sensor cannot detect contact yet.
    if (Serial.available()) {
        const int command = Serial.read();
        if (command == 'm' || command == 'M') {
            Serial.printf("\n>>> [%lu ms] MANUAL MARK <<<\n",
                static_cast<unsigned long>(millis()));
        }
    }
    if (pulse.finger != previous_contact) {
        previous_contact = pulse.finger;
        Serial.printf("\n>>> [%lu ms] %s <<<\n",
            static_cast<unsigned long>(millis()),
            pulse.finger ? "CONTACT DETECTED" : "CONTACT OR DATA LOST");
    }

    const WaterData water = water_read();

    // Датчики

    button_update();

    // Решение о состоянии
    State state = compute_state(
        water.state == WATER_CONTACT,
        movement,
        button_alarm()
    );

    lora_update(state);

    // Индикация
    led_update(state);
    vibro_update(state);

    // Лог раз в 2 секунды
    if (now - last_log_ms >= 2000) {
        last_log_ms = now;

        Serial.printf("STATE:%-11s  WATER:%s(%d)  BTN:%d  ",
            state_name(state),
            water.state == WATER_CONTACT ? "WET" : "DRY",
            water.raw,
            button_alarm());

        // Упрощенный лог
        Serial.printf("PAT:%d n=%d\n", 
            (int)movement.pattern, 
            movement.samples);

        Serial.printf("peers: %d/%d  any_alarm:%d\n",
            lora_status().peers_online,
            lora_status().peers_total,
            lora_status().any_alarm);

        const char *pulse_status = !pulse_ready ? "INIT_FAILED" :
            !pulse.finger ? "NO_CONTACT_OR_DATA" :
            pulse.bpm == 0 ? "ACQUIRING" : "ESTIMATE";
        Serial.printf("[%lu ms] PULSE:%s CONTACT:%d BPM:%d IR:%ld RED:%ld\n",
            static_cast<unsigned long>(now), pulse_status, pulse.finger, pulse.bpm,
            static_cast<long>(pulse.ir), static_cast<long>(pulse.red));
    }
        

    delay(10);
}
