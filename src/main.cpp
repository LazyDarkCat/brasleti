#include <Arduino.h>
#include <Wire.h>

#include "config.h"
#include "sensors/mpu.h"
#include "sensors/mpu_buffer.h"
#include "sensors/mpu_filter.h"
#include "sensors/water.h"
#include "ui/button.h"
#include "indicators/led.h"
#include "indicators/vibro.h"
#include "logic/logic.h"
#include "radio/lora.h"

static MovementInfo movement = {};
static uint32_t last_log_ms = 0;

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

    Serial.println("=== READY ===");
}

void loop() {
    const uint32_t now = millis();

    // filter_update() сам читает MPU и наполняет буфер.
    // Вызываем каждый цикл (~100 Гц), результат — свежий MovementInfo.
    movement = filter_update();

    // Датчики
    WaterData water = water_read();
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

    // Лог раз в 200 мс
    if (now - last_log_ms >= 200) {
        last_log_ms = now;

        Serial.printf("STATE:%-11s  WATER:%s(%d)  BTN:%d  ",
            state_name(state),
            water.state == WATER_CONTACT ? "WET" : "DRY",
            water.raw,
            button_alarm());

        if (movement.samples < 50) {
            Serial.printf("MPU:WAIT n=%d\n", movement.samples);
        } else {
            Serial.printf("PAT:%d n=%d a=%.2f std=%.2f g=%.0f\n",
                (int)movement.pattern,
                movement.samples,
                movement.mean_accel,
                movement.std_accel,
                movement.mean_gyro);
        }
        Serial.printf("peers: %d/%d  any_alarm:%d\n",
              lora_status().peers_online,
              lora_status().peers_total,
              lora_status().any_alarm);
    }

    delay(10);
}