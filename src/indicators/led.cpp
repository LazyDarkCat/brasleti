#include "led.h"
#include <Arduino.h>
#include "../config.h"

void led_init() {
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);
}

void led_update(State state, const LinkStatus& link, uint32_t muted_id) {
    uint32_t now = millis();

    // 1. Своя тревога (быстрое мигание)
    if (state == State::WET_DANGER || state == State::MANUAL_ALARM) {
        digitalWrite(PIN_LED, (now / 150) % 2 == 0 ? HIGH : LOW); 
        return;
    }
    
    // 2. Чужая тревога (медленное мигание)
    bool peer_alarm = link.any_alarm && (link.alarm_from != muted_id);
    if (peer_alarm) {
        digitalWrite(PIN_LED, (now / 500) % 2 == 0 ? HIGH : LOW); 
        return;
    }

    // 3. В воде (WET_SAFE) — горит постоянно
    if (state == State::WET_SAFE) {
        digitalWrite(PIN_LED, HIGH);
        return;
    }

    // 4. Обычный режим (DRY) — Heartbeat (короткая вспышка раз в 5 секунд)
    // Вместо delay(15) используем остаток от деления
    if (now % 5000 < 15) {
        digitalWrite(PIN_LED, HIGH);
    } else {
        digitalWrite(PIN_LED, LOW);
    }
}