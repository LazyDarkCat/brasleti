#include "led.h"
#include <Arduino.h>
#include "../config.h"

void led_init() {
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);
}

void led_update(State state, const LinkStatus& link, uint32_t muted_id) {
    // 1. Своя тревога
    if (state == State::WET_DANGER || state == State::MANUAL_ALARM) {
        digitalWrite(PIN_LED, (millis() / 150) % 2 == 0 ? HIGH : LOW); 
        return;
    }
    
    // 2. Чужая тревога (с проверкой на мьют)
    bool peer_alarm = link.any_alarm && (link.alarm_from != muted_id);
    if (peer_alarm) {
        digitalWrite(PIN_LED, (millis() / 500) % 2 == 0 ? HIGH : LOW); 
        return;
    }

    // 3. Обычный режим
    digitalWrite(PIN_LED, state == State::WET_SAFE ? HIGH : LOW);
}