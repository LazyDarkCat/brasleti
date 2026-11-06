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

    // 2. MPU (раз в 50 мс)
    static uint32_t last_mpu_ms = 0;
    if (now - last_mpu_ms >= 100) {
        last_mpu_ms = now;
        movement = filter_update();
    }

    // 3. ПУЛЬС (раз в 500 мс)
    static uint32_t last_pulse_ms = 0;
    if (now - last_pulse_ms >= 500) {
        last_pulse_ms = now;
        pulse = pulse_read(); // <-- Читаем структуру
    }

    // 4. ВОДА
    WaterData water = water_read();

    // water.is_salt = true;   // Говорим, что мы в море
    // pulse.is_worn = true;   // Говорим, что браслет надет

    // 5. ЛОГИКА
    State state = compute_state(water, movement, pulse, button_alarm());

    // 6. ДЕЙСТВИЯ
    lora_update(state);
    led_update(state);
    vibro_update(state);

    // 7. ЛОГИ
    if (now - last_log_ms >= 2000) {
        last_log_ms = now;

        const char* water_str = !water.state ? "DRY" : (water.is_salt ? "SALT" : "FRESH");
        
        Serial.println("--------------------------------------------------");
        Serial.printf("STATE : %-11s | WATER: %-5s (%d) | WORN: %d\n", 
                      state_name(state), water_str, water.raw, pulse.is_worn);
                      
        // Выводим bpm (который всегда 0)
        Serial.printf("SENSORS: PAT:%d n=%d | BTN:%d | BPM:%d\n", 
                      (int)movement.pattern, movement.samples, button_alarm(), pulse.bpm);
                      
        Serial.printf("RADIO : Peers %d/%d | Any Alarm: %d\n", 
                      lora_status().peers_online, lora_status().peers_total, lora_status().any_alarm);
    }

    vTaskDelay(10);
}