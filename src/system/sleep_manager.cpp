#include "sleep_manager.h"
#include "../config.h"
#include <esp_sleep.h>
#include <esp_system.h>

// Переводим минуты в микросекунды (1 минута = 60 * 1 000 000 мкс)
#define SLEEP_TIME_US ((uint64_t)WAKE_INTERVAL_MIN * 60ULL * 1000000ULL)

WakeReason sleep_get_wake_reason() {
    esp_sleep_wakeup_cause_t reason = esp_sleep_get_wakeup_cause();
    if (reason == ESP_SLEEP_WAKEUP_TIMER) return WakeReason::TIMER;
    if (reason == ESP_SLEEP_WAKEUP_EXT0)  return WakeReason::BUTTON;
    return WakeReason::COLD_BOOT;
}

void sleep_go_to_sleep() {
    Serial.println("SLEEP: Preparing to sleep...");
    
    digitalWrite(PIN_LED, LOW);
    digitalWrite(PIN_VIBRO, LOW);
    digitalWrite(PIN_VEXT, HIGH); 

    esp_sleep_enable_timer_wakeup(SLEEP_TIME_US);
    esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_BUTTON, 0); 

    Serial.printf("SLEEP: Entering Deep Sleep for %d min.\n", WAKE_INTERVAL_MIN);
    Serial.flush(); 
    esp_deep_sleep_start();
}