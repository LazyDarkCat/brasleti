#include "logic.h"
#include <Arduino.h>

// Тревога автоматически снимется через 15 минут (в миллисекундах)
#define ALARM_TIMEOUT_MS (15ULL * 60 * 1000)

State compute_state(const WaterData& water, const MovementInfo& m, const PulseData& pulse, bool manual_alarm, bool force_cancel) {
    static bool alarm_active = false;       
    static uint32_t alarm_start_time = 0;   
    static uint32_t drowning_since = 0;     

    // 1. Отмена тревоги кнопкой (5 сек)
    if (force_cancel) {
        alarm_active = false;
        alarm_start_time = 0;
        drowning_since = 0;
    }

    // 2. Автоматический сброс по таймауту (15 мин)
    if (alarm_active && alarm_start_time > 0 && (millis() - alarm_start_time > ALARM_TIMEOUT_MS)) {
        alarm_active = false;
        drowning_since = 0;
    }

    // 3. Если тревога уже горит — она залипла (не важно, есть вода или нет)
    if (alarm_active) {
        return manual_alarm ? State::MANUAL_ALARM : State::WET_DANGER;
    }

    // 4. Ручной SOS по кнопке (3 клика)
    if (manual_alarm) {
        alarm_active = true;
        alarm_start_time = millis();
        return State::MANUAL_ALARM;
    }

    // 5. Детектор утопления (ТОЛЬКО ТРЯСКА, проверка воды отключена для тревоги)
    if (m.pattern == PATTERN_DROWNING) {
        if (!drowning_since) drowning_since = millis();
        if (millis() - drowning_since >= 3000) { // 3 секунды тряски
            alarm_active = true;
            alarm_start_time = millis();
            return State::WET_DANGER;
        }
    } else {
        drowning_since = 0;
    }

    // 6. Базовое состояние (если тревоги нет) — зависит только от наличия СОЛЕНОЙ воды
    if (water.is_salt) {
        return State::WET_SAFE; // Горит белый светодиод
    } else {
        return State::DRY;      // Светодиод выключен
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