#pragma once
#include "mpu_buffer.h"

enum MovementPattern {
    PATTERN_IDLE,           // покой / ходьба
    PATTERN_SWIMMING,       // спокойное плавание (периодичное)
    PATTERN_DROWNING,       // барахтанье (хаотичное)
    PATTERN_WASHING_HANDS   // мытьё рук
};

struct MovementInfo {
    MovementPattern pattern;
    int samples;            // оставим для логов в main.cpp
};

// Обновляет буфер и возвращает паттерн
MovementInfo filter_update();