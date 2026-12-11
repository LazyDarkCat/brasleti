#include <Arduino.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "config.h"             // <--- Добавлен для SLEEP_TIMEOUT_MS
#include "display/display.h"
#include "sensors/mpu.h"
#include "logic/mpu_buffer.h"
#include "logic/mpu_filter.h"
#include "sensors/water.h"
#include "sensors/pulse.h"
#include "sensors/battery.h"
#include "ui/button.h"
#include "indicators/led.h"
#include "indicators/vibro.h"
#include "logic/logic.h"
#include "radio/lora.h"
#include "system/sleep_manager.h"

static bool mpu_ok = false;
static bool pulse_ok = false;
static bool battery_sampled = false;
static MovementInfo movement = {};
static PulseData pulse = {};
static BatteryInfo battery = {0.0f, 0, false};
static uint32_t last_log_ms = 0;

void setup() {
    Serial.begin(115200);
    delay(500); 
    Wire1.setTimeOut(50); // Защита шины I2C от зависаний
    Serial.println("\n=== BRACELET WAKE ===");

    WakeReason reason = sleep_get_wake_reason();

    // Если проснулись по таймеру — делаем быструю проверку
    if (reason == WakeReason::TIMER) {
        Serial.println("SYSTEM: Woke up by timer. Fast check...");
        
        // 1. Проверяем надетость
        pulse_init();
        delay(2000); // Даем датчику пульса прогреться
        pulse = pulse_read();
        
        if (!pulse.is_worn) {
            Serial.println("SYSTEM: Not worn. Sleeping.");
            sleep_go_to_sleep();
        }

        // 2. Если надет, слушаем эфир 10 секунд (ищем сеть)
        lora_init();
        Serial.println("SYSTEM: Worn. Searching for network (10s)...");
        uint32_t start = millis();
        while (millis() - start < 10000) {
            lora_update(State::DRY); 
            delay(10);
        }

        if (lora_status().peers_online == 0) {
            Serial.println("SYSTEM: No network. Sleeping.");
            sleep_go_to_sleep();
        }
    }

    // --- Если мы тут, значит: либо COLD_BOOT, либо BUTTON, либо прошли проверку ---
    Serial.println("SYSTEM: Full wake up. Initializing all systems...");
    
    display_init();
    mpu_ok = mpu_init();
    if (!mpu_ok) Serial.println("MPU INIT FAILED");
    if (!lora_init()) Serial.println("LORA FAILED"); 
    pulse_ok = pulse_init();
    if (!pulse_ok) Serial.println("PULSE INIT FAILED");
    
    buffer_init();
    water_init();
    button_init();
    led_init();
    vibro_init();
    battery_init();

    Serial.println("=== READY ===");
}

void loop() {
    const uint32_t now = millis();

    // 1. КНОПКА
    static uint32_t muted_alarm_id = 0; 
    button_update();

    bool force_cancel = button_consume_hold();

    if (force_cancel) {
        if (button_alarm()) {
            button_clear_alarm();
        }
        else if (lora_status().any_alarm) {
            if (muted_alarm_id == lora_status().alarm_from) {
                muted_alarm_id = 0; // Размьютить
            } else {
                muted_alarm_id = lora_status().alarm_from; // Замьютить
            }
        }
    }

    if (!lora_status().any_alarm) {
        muted_alarm_id = 0;
    }

    // 2. ЛОГИКА
    WaterData water = water_read();
    
    // ТЕСТОВАЯ ОБМАНКА ВОДЫ (раскомментируй, если тестируешь без воды)
    // water.is_salt = true;   

    State state = compute_state(water, movement, pulse, button_alarm(), force_cancel);

    // Если тревога была, а теперь стала безопасной — очищаем буфер MPU!
    static State prev_state = State::DRY;
    if ((prev_state == State::WET_DANGER || prev_state == State::MANUAL_ALARM) && 
        (state == State::DRY || state == State::WET_SAFE)) {
        buffer_init(); 
        movement = {}; 
    }
    prev_state = state;

    // 3. ЧТЕНИЕ ДАТЧИКОВ
    static uint32_t last_mpu_ms = 0;
    if (now - last_mpu_ms >= 50) {
        last_mpu_ms = now;
        movement = filter_update();
    }

    static uint32_t last_pulse_ms = 0;
    if (now - last_pulse_ms >= 500) {
        last_pulse_ms = now;
        pulse = pulse_read();
    }

    static uint32_t last_bat_ms = 0;
    if (now - last_bat_ms >= 5000) {
        last_bat_ms = now;
        battery = battery_read();
        battery_sampled = true;
    }

    // 4. ДЕЙСТВИЯ
    lora_update(state);
    led_update(state, lora_status(), muted_alarm_id);
    vibro_update(state, lora_status(), muted_alarm_id);

    // 5. ЛОГИКА СНА
    static uint32_t last_active_ms = 0;
    
    bool is_alarm = (state == State::WET_DANGER || state == State::MANUAL_ALARM);
    bool has_peers = (lora_status().peers_online > 0);
    
    // Браслет активен, если он надет, есть сеть или идет тревога
    bool is_active = pulse.is_worn || has_peers || is_alarm;

    // Если активны — продлеваем "жизнь" таймеру
    if (is_active) {
        last_active_ms = now;
    }

    // Если не активны дольше SLEEP_TIMEOUT_MS (3 минуты) — уходим в сон
    if (!is_active && (now - last_active_ms > SLEEP_TIMEOUT_MS)) {
        sleep_go_to_sleep();
    }

    // 6. ЛОГИ (раз в 2 секунды)
    if (now - last_log_ms >= 2000) {
        last_log_ms = now;

        const char* water_str = !water.state ? "DRY" : (water.is_salt ? "SALT" : "FRESH");
        
        const char* pat_str = "UNKNOWN";
        switch(movement.pattern) {
            case PATTERN_IDLE:          pat_str = "IDLE"; break;
            case PATTERN_SWIMMING:      pat_str = "SWIM"; break;
            case PATTERN_DROWNING:      pat_str = "DROWN"; break;
        }
        
        display_update(state, water_str, pat_str, pulse.is_worn, mpu_ok, pulse_ok,
                       lora_status(), battery, battery_sampled);

        Serial.println("--------------------------------------------------");
        Serial.printf("STATE : %-11s | WATER: %-5s (%d) | WORN: %d\n", 
                      state_name(state), water_str, water.raw, pulse.is_worn);
                      
        Serial.printf("SENSORS: PAT:%s n=%d | BTN:%d\n", 
                      pat_str, movement.samples, button_alarm());
        
        Serial.printf("METRICS: std_a=%.2f | mean_g=%.0f\n", 
                      movement.std_accel, movement.mean_gyro);
                      
        Serial.printf("RADIO : Peers %d/%d | Any Alarm: %d\n", 
                      lora_status().peers_online, lora_status().peers_total, lora_status().any_alarm);

        Serial.printf("BATTERY: %d%% (%.2fV) | CHARGING: %d\n", 
                      battery.percentage, battery.voltage, battery.is_charging);
    }

    vTaskDelay(10);
}