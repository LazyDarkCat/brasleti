#pragma once
#include <stdint.h>

struct PulseData {
    bool is_worn;  // true = браслет на руке
    int  bpm;      // Заглушка: пока всегда 0, потом напишем алгоритм
};

bool pulse_init();
PulseData pulse_read();