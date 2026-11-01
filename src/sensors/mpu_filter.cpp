#include "mpu_filter.h"
#include <math.h>
#include <cstring>

// ==================== локальные хелперы ====================

static inline float mag_accel(const MPUData& d) {
    return sqrtf(d.ax*d.ax + d.ay*d.ay + d.az*d.az);
}

static inline float mag_gyro(const MPUData& d) {
    return sqrtf(d.gx*d.gx + d.gy*d.gy + d.gz*d.gz);
}

// Считает статистику и сразу классифицирует
static MovementPattern classify(const MPUData* data, int n) {
    if (n < 50) return PATTERN_IDLE;

    float mean_a = 0, mean_g = 0;
    for (int i = 0; i < n; i++) {
        mean_a += mag_accel(data[i]);
        mean_g += mag_gyro(data[i]);
    }
    mean_a /= n;
    mean_g /= n;

    float std_a = 0;
    for (int i = 0; i < n; i++) {
        float da = mag_accel(data[i]) - mean_a;
        std_a += da * da;
    }
    std_a = sqrtf(std_a / n);

    // Покой: BNO055 выдает 0g в покое
    if (std_a < 0.05f && mean_g < 10.0f) {
        return PATTERN_IDLE;
    }

    // Барахтанье: сильный разброс + высокое вращение
    if (std_a > 0.4f && mean_g > 100.0f) {
        return PATTERN_DROWNING;
    }

    // Периодичность (автокорреляция) для плавания
    if (n >= 60) {
        static float sig[BUFFER_CAPACITY];
        float sig_mean = 0;
        for (int i = 0; i < n; i++) {
            sig[i] = mag_accel(data[i]);
            sig_mean += sig[i];
        }
        sig_mean /= n;

        float var = 0;
        for (int i = 0; i < n; i++) {
            float d = sig[i] - sig_mean;
            var += d * d;
        }
        var /= n;

        if (var > 1e-4f) {
            float best = 0;
            const int min_lag = 10;
            int max_lag = (n < 100) ? n / 2 : 100;

            for (int lag = min_lag; lag <= max_lag; lag++) {
                float corr = 0;
                int cnt = 0;
                for (int i = 0; i + lag < n; i++) {
                    corr += (sig[i] - sig_mean) * (sig[i + lag] - sig_mean);
                    cnt++;
                }
                corr /= (var * cnt);
                if (corr > best) best = corr;
            }
            // Если высокая периодичность и есть движение
            if (best > 0.4f && std_a > 0.05f) {
                return PATTERN_SWIMMING;
            }
        }
    }

    // Легкая активность
    if (std_a > 0.02f && mean_g < 80.0f) {
        return PATTERN_WASHING_HANDS;
    }

    return PATTERN_IDLE;
}

// ==================== публичная функция ====================

MovementInfo filter_update() {
    buffer_update();
    int n = buffer_get_count();

    MovementInfo info;
    info.samples = n;

    if (n < 50) {
        info.pattern = PATTERN_IDLE;
    } else {
        info.pattern = classify(buffer_get_array(), n);
    }

    return info;
}