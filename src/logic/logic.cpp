#include "logic.h"
#include <Arduino.h>

State compute_state(const WaterData& water, const MovementInfo& m, const PulseData& pulse, bool manual_alarm) {
    // 1. Ручной SOS — приоритет над всем
    if (manual_alarm) return State::MANUAL_ALARM;

    // 2. Определяем, находимся ли мы в реальной опасности.
    // Опасность = это соленая вода И браслет надет на руку.
    bool in_danger = water.is_salt && pulse.is_worn;

    // 3. Если мы не в опасности (сухо, пресная вода, или браслет снят) — мы SAFE.
    if (!in_danger) {
        // Важно: сбрасываем таймеры, чтобы если браслет снимут во время тревоги, она отменилась
        static uint32_t drowning_since = 0;
        static uint32_t calm_since = 0;
        static bool confirmed_danger = false;
        
        drowning_since = 0;
        calm_since = 0;
        confirmed_danger = false;
        
        return State::DRY; // Можно вернуть DRY, так как опасности нет
    }

    // 4. В воде: DROWNING должен держаться 3 секунды
    // (переменные static, чтобы сохранять состояние между вызовами функции)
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