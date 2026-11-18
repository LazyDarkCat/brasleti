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

// Таймеры для разгрузки I2C
static uint32_t last_mpu_ms = 0;
static uint32_t last_pulse_ms = 0;

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n=== BRACELET START ===");

    if (!mpu_init()) Serial.println("MPU INIT FAILED");
    if (!lora_init()) Serial.println("LORA FAILED");
    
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
    static uint32_t muted_alarm_id = 0; // ID того, кого мы замьютили
    button_update();

    // Обработка зажатия кнопки на 5 секунд
    if (button_consume_hold()) {
        // Если у нас своя ручная тревога — сбрасываем её
        if (button_alarm()) {
            button_clear_alarm();
        }
        // Если у соседа тревога, мы ее мьютим (или размьютим, если уже был мьют)
        else if (lora_status().any_alarm) {
            if (muted_alarm_id == lora_status().alarm_from) {
                muted_alarm_id = 0; // Размьютить
            } else {
                muted_alarm_id = lora_status().alarm_from; // Замьютить
            }
        }
    }

    // Если тревоги больше нет ни у кого, сбрасываем мьют
    if (!lora_status().any_alarm) {
        muted_alarm_id = 0;
    }

    // 2. ЛОГИКА (вычисляем состояние на основе предыдущих данных)
    // 4. ВОДА
    WaterData water = water_read();

    // 5. ЛОГИКА
    PulseData dummy_pulse = {true, 0}; // <--- ЗАГЛУШКА (надет, пульс 0)
    
    State state = compute_state(water, movement, dummy_pulse, button_alarm(), false); 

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

    // 5. ДЕЙСТВИЯ
    lora_update(state);
    led_update(state, lora_status(), muted_alarm_id);
    vibro_update(state, lora_status(), muted_alarm_id);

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
        Serial.printf("STATE : %-11s | WATER: %-5s (%d)", 
                      state_name(state), water_str, water.raw);
                      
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