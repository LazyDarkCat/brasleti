#pragma once
#include "mpu_buffer.h"

enum MovementPattern {
    PATTERN_IDLE,           // покой / ходьба
    PATTERN_FREEFALL,       // свободное падение
    PATTERN_SWIMMING,       // спокойное плавание (периодичное)
    PATTERN_DROWNING,       // барахтанье (хаотичное)
    PATTERN_WASHING_HANDS   // мытьё рук
};

struct MovementInfo {
    MovementPattern pattern;
    float mean_accel;    // средняя магнитуда ускорения, g
    float std_accel;     // std ускорения
    float mean_gyro;     // средняя магнитуда вращения, °/с
    float std_gyro;      // std вращения
    float periodicity;   // 0..1, насколько движение ритмичное
    float tilt;          // средний угол от вертикали, 0..180°
    int   samples;       // сколько сэмплов было в буфере
};

// Единая точка входа: обновляет буфер, считает статистику, возвращает структуру
MovementInfo filter_update();