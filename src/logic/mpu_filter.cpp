#include "mpu_filter.h"
#include "mpu_buffer.h"
#include "../sensors/mpu.h"
#include <math.h>

static inline float mag_accel(const MPUData& d) {
    return sqrtf(d.ax*d.ax + d.ay*d.ay + d.az*d.az);
}

static inline float mag_gyro(const MPUData& d) {
    return sqrtf(d.gx*d.gx + d.gy*d.gy + d.gz*d.gz);
}

static MovementPattern classify(const MPUData* data, int n, MovementInfo& info) {
    if (n < 50) return PATTERN_IDLE;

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

    // --- ЛОГИКА НА ОСНОВЕ ТВОИХ ЗАМЕРОВ ---
    
    // 1. ПОКОЙ (на столе или рука висит)
    if (info.std_accel < 0.05f) {
        return PATTERN_IDLE;
    }
    
    // 2. БАРАХТАНЬЕ (DROWNING) - резкие удары (у тебя было > 1.2, ставим порог 0.7)
    if (info.std_accel > 0.7f) {
        return PATTERN_DROWNING;
    }
    
    // 3. ПЛАВАНИЕ (всё остальное, что плавно шевелится: брасс, лягушка)
    return PATTERN_SWIMMING;
}

MovementInfo filter_update() {
    buffer_update();
    int n = buffer_get_count();
    
    MovementInfo info = {};
    info.samples = n;

    if (n < 50) {
        info.pattern = PATTERN_IDLE;
    } else {
        info.pattern = classify(buffer_get_array(), n, info);
    }

    return info;
}