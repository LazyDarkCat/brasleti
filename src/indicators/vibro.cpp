#include "vibro.h"
#include <Arduino.h>
#include "../config.h"

void vibro_init() {
    pinMode(PIN_VIBRO, OUTPUT);
    digitalWrite(PIN_VIBRO, LOW);
}

void vibro_update(State state, const LinkStatus& link, uint32_t muted_id) {
    // 1. Своя тревога
    if (state == State::WET_DANGER || state == State::MANUAL_ALARM) {
        digitalWrite(PIN_VIBRO, (millis() % 1000) < 200 ? HIGH : LOW);
        return;
    }
    
    // 2. Чужая тревога (с проверкой на мьют)
    bool peer_alarm = link.any_alarm && (link.alarm_from != muted_id);
    if (peer_alarm) {
        uint32_t phase = millis() % 3000;
        digitalWrite(PIN_VIBRO, ((phase < 100) || (phase > 200 && phase < 300)) ? HIGH : LOW);
        return;
    }

    // 3. Покой
    digitalWrite(PIN_VIBRO, LOW);
}