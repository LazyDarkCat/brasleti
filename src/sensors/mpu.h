#pragma once
#include <Arduino.h>

struct MPUData {
    float ax, ay, az;     // ускорение
    float gx, gy, gz;     // угловая скорость
    float temp;           // температура
    bool success = false; // удалось или нет
};

bool mpu_init();
MPUData mpu_read();
