#include "logic.h"
#include <Arduino.h>

// Тревога автоматически снимется через 15 минут (в миллисекундах)
#define ALARM_TIMEOUT_MS (15ULL * 60 * 1000)

State compute_state(const WaterData& water, const MovementInfo& m, const PulseData& pulse, bool manual_alarm, bool force_cancel) {
    static bool alarm_active = false;       // Флаг "залипшей" тревоги
    static uint32_t alarm_start_time = 0;   // Время включения тревоги
    static uint32_t drowning_since = 0;     // Таймер для подтверждения утопления (3 сек)

    // 1. Проверка на принудительную отмену (кнопка зажата 5 секунд)
    if (force_cancel) {
        alarm_active = false;
        alarm_start_time = 0;
        drowning_since = 0;
        // manual_alarm сбрасывается в button_clear_alarm() внутри main.cpp
    }

    // 2. Проверка таймаута (15 минут)
    if (alarm_active && alarm_start_time > 0 && (millis() - alarm_start_time > ALARM_TIMEOUT_MS)) {
        alarm_active = false;
        drowning_since = 0;
    }

    // 3. Если тревога УЖЕ активна (залипла), мы её не выключаем, 
    // даже если человек убрал палец (пульсометр потерял контакт)
    if (alarm_active) {
        return manual_alarm ? State::MANUAL_ALARM : State::WET_DANGER;
    }

    // 4. Если тревога НЕ активна, проверяем условия для её включения
    if (manual_alarm) {
        // Включаем по кнопке
        alarm_active = true;
        alarm_start_time = millis();
        return State::MANUAL_ALARM;
    }

    // Для АВТОМАТИЧЕСКОЙ тревоги нужно быть в соленой воде И браслет должен быть надет
    // (Это проверяется только в момент включения! Когда тревога горит, палец уже не важен).
    bool in_danger = water.is_salt && pulse.is_worn;
    
    if (!in_danger) {
        drowning_since = 0;
        return State::DRY; 
    }

    // Логика обнаружения утопления
    if (m.pattern == PATTERN_DROWNING) {
        if (!drowning_since) drowning_since = millis();
        if (millis() - drowning_since >= 3000) {
            // 3 секунды хаотичного движения - ВКЛЮЧАЕМ ТРЕВОГУ
            alarm_active = true;
            alarm_start_time = millis();
            return State::WET_DANGER;
        }
    } else {
        drowning_since = 0;
    }

    return State::WET_SAFE;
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