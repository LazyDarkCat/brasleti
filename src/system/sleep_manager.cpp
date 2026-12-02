#include "sleep_manager.h"
#include "../config.h"
#include <esp_sleep.h>
#include <esp_system.h>

// Время сна: 1 минута (в микросекундах)
#define SLEEP_TIME_US (60ULL * 1000000ULL) 

WakeReason sleep_get_wake_reason() {
    esp_sleep_wakeup_cause_t reason = esp_sleep_get_wakeup_cause();
    if (reason == ESP_SLEEP_WAKEUP_TIMER) return WakeReason::TIMER;
    if (reason == ESP_SLEEP_WAKEUP_EXT0)  return WakeReason::BUTTON;
    return WakeReason::COLD_BOOT;
}

void sleep_go_to_sleep() {
    Serial.println("SLEEP: Preparing to sleep...");
    
    // 1. Выключаем всю индикацию и периферию
    digitalWrite(PIN_LED, LOW);
    digitalWrite(PIN_VIBRO, LOW);
    digitalWrite(PIN_VEXT, HIGH); // Отключаем питание OLED и датчиков на шине Vext

    // 2. Настраиваем пробуждение по таймеру (1 минута)
    esp_sleep_enable_timer_wakeup(SLEEP_TIME_US);
    
    // 3. Настраиваем пробуждение по кнопке (GPIO 6, нажатие замыкает на GND -> LOW)
    esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_BUTTON, 0); 

    Serial.println("SLEEP: Entering Deep Sleep now.");
    Serial.flush(); // Ждем, пока весь текст выведется в консоль
    esp_deep_sleep_start();
}

void sleep_blink_heartbeat() {
    // Короткая вспышка (15 мс) раз в 5 секунд
    static uint32_t last_blink = 0;
    uint32_t now = millis();
    
    if (now - last_blink >= 5000) {
        digitalWrite(PIN_LED, HIGH);
        delay(15); // Мигаем 15 миллисекунд (глаз заметит)
        digitalWrite(PIN_LED, LOW);
        last_blink = now;
    }
}