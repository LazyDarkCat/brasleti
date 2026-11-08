#include "logic.h"
#include <Arduino.h>

State compute_state(const WaterData& water, const MovementInfo& m, const PulseData& pulse, bool manual_alarm, bool force_cancel) {
    static uint32_t drowning_since = 0;
    static bool confirmed_danger = false;

    // 1. Принудительная отмена (удержание кнопки 5 сек)
    if (force_cancel) {
        drowning_since = 0;
        confirmed_danger = false;
        manual_alarm = false;
    }

    // 2. Ручной SOS (3 клика)
    if (manual_alarm) {
        return State::MANUAL_ALARM;
    }

    // 3. Мы в опасности только если соленая вода + надет
    bool in_danger = water.is_salt && pulse.is_worn;

    if (!in_danger) {
        // Если мы на суше, в пресной воде или сняли браслет — сбрасываем ВСЁ
        drowning_since = 0;
        confirmed_danger = false;
        return State::DRY; 
    }

    // 4. Логика утопления (ЗАЛИПАНИЕ)
    bool drowning_now = (m.pattern == PATTERN_DROWNING);

    if (!confirmed_danger) {
        // Ждем 3 секунды хаотичного движения, чтобы подтвердить тревогу
        if (drowning_now) {
            if (!drowning_since) drowning_since = millis();
            if (millis() - drowning_since >= 3000) {
                confirmed_danger = true;
            }
        } else {
            drowning_since = 0; // если успокоился до истечения 3 секунд, таймер сбрасывается
        }
        return State::WET_SAFE; 
    } else {
        // ТРЕВОГА ПОДТВЕРЖДЕНА! Теперь она не отключится сама, 
        // даже если паттерн сменится на IDLE (человек потерял сознание).
        return State::WET_DANGER;
    }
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