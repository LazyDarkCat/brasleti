#pragma once
#include <stdint.h>

struct PulseData {
    int32_t ir;        // Сырое значение ИК-света
    int32_t red;       // Сырое значение красного света
    int     bpm;       // Пульс (ударов в минуту)
    bool    finger;    // Приложен ли палец (датчик видит кожу)
};

bool pulse_init();
PulseData pulse_read();