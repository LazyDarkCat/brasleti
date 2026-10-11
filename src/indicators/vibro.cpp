#include "vibro.h"
#include <Arduino.h>
#include "config.h"

static bool vibro_on = false;
static uint32_t last_toggle = 0;

void vibro_init() {
    pinMode(PIN_VIBRO, OUTPUT);
    digitalWrite(PIN_VIBRO, LOW);
}

void vibro_update(State state) {
    bool on;

    switch (state) {
        case State::DRY:
        case State::WET_SAFE:
            on = false;                          // не вибрирует
            break;

        case State::WET_DANGER:
        case State::MANUAL_ALARM:
            // Вибрирует короткими импульсами: 200 мс вибро, 800 мс пауза
            on = (millis() % 1000) < 200;
            break;

        default:
            on = false;
    }

    digitalWrite(PIN_VIBRO, on ? HIGH : LOW);
}