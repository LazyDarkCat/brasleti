#pragma once
#include <stdint.h>

struct BatteryInfo {
    float voltage;      // Сырое напряжение (для дебага)
    int   percentage;   // Заряд в процентах (0-100)
    bool  is_charging;  // true = подключен Type-C / идет зарядка
};

void battery_init();
BatteryInfo battery_read();