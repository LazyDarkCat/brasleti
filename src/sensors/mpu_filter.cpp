#include "mpu_filter.h"
#include <math.h>

static inline float mag_accel(const MPUData& d) {
    return sqrtf(d.ax*d.ax + d.ay*d.ay + d.az*d.az);
}

static inline float mag_gyro(const MPUData& d) {
    return sqrtf(d.gx*d.gx + d.gy*d.gy + d.gz*d.gz);
}

static MovementPattern classify(const MPUData* data, int n, MovementInfo& info) {
    if (n < 30) return PATTERN_IDLE; // Для старого буфера хватит 30 сэмплов

    float mean_a = 0, mean_g = 0;
    for (int i = 0; i < n; i++) {
        mean_a += mag_accel(data[i]);
        mean_g += mag_gyro(data[i]);
    }
    info.mean_accel = mean_a / n;
    info.mean_gyro  = mean_g / n;

    float std_a = 0;
    for (int i = 0; i < n; i++) {
        float da = mag_accel(data[i]) - info.mean_accel;
        std_a += da * da;
    }
    info.std_accel = sqrtf(std_a / n);

    // --- ЛОГИКА ДЛЯ MPU6050 ---
    
    // 1. ПОКОЙ (на столе). У MPU6050 небольшой шум, поэтому ставим 0.1
    if (info.std_accel < 0.1f && info.mean_gyro < 20.0f) {
        return PATTERN_IDLE;
    }
    
    // 2. БАРАХТАНЬЕ (DROWNING - тряска). 
    // Здесь важны ОБА параметра: и сильные рывки (std_a), и дикое вращение (mean_g)
    if (info.std_accel > 0.4f && info.mean_gyro > 150.0f) {
        return PATTERN_DROWNING;
    }
    
    // 3. ПЛАВАНИЕ (всё остальное). При плавании вращение есть, но оно плавное.
    return PATTERN_SWIMMING;
}

MovementInfo filter_update() {
    buffer_update();
    int n = buffer_get_count();
    
    MovementInfo info = {};
    info.samples = n;

    if (n < 30) {
        info.pattern = PATTERN_IDLE;
    } else {
        info.pattern = classify(buffer_get_array(), n, info);
    }

    return info;
}