#include "led.h"
#include <Arduino.h>
#include "config.h"

void led_init() {
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);
}

void led_update(State state) {
    bool on;

    switch (state) {
        case State::DRY:
            on = false;                        // сухо — выкл
            break;
        case State::WET_SAFE:
            on = true;                         // в воде спокойно — горит
            break;

        case State::WET_DANGER:
        case State::MANUAL_ALARM:
            on = (millis() / 150) % 2 == 0;         // опасно или кнопка — мигает
            break;
            
        default:
            on = false;
    }

    digitalWrite(PIN_LED, on ? HIGH : LOW);
}