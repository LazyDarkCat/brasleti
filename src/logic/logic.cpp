#include "logic.h"
#include <Arduino.h>

State compute_state(bool wet, const MovementInfo& m, bool manual_alarm) {
    // 1. Ручной SOS — приоритет над всем
    if (manual_alarm) return State::MANUAL_ALARM;

    // 2. Не в воде — DRY, что бы MPU ни показывал
    if (!wet) return State::DRY;

    // 3. В воде: DROWNING должен держаться 3 секунды
    static uint32_t drowning_since = 0;
    static uint32_t calm_since = 0;
    static bool confirmed_danger = false;

    bool drowning_now = (m.pattern == PATTERN_DROWNING);

    if (drowning_now) {
        calm_since = 0;
        if (!drowning_since) drowning_since = millis();
        if (millis() - drowning_since >= 3000) confirmed_danger = true;
    } else {
        drowning_since = 0;
        if (confirmed_danger) {
            if (!calm_since) calm_since = millis();
            if (millis() - calm_since >= 2000) {
                confirmed_danger = false;
                calm_since = 0;
            }
        }
    }

    return confirmed_danger ? State::WET_DANGER : State::WET_SAFE;
}

const char* state_name(State s) {
    switch (s) {
        case State::DRY:          return "DRY";
        case State::WET_SAFE:     return "WET_SAFE";
        case State::WET_DANGER:   return "WET_DANGER";
        case State::MANUAL_ALARM: return "MANUAL_ALARM";
    }
    return "UNKNOWN";
}