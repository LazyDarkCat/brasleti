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

// --- 1. Статистика: mean и std по accel и gyro ---
static void compute_stats(const MPUData* data, int n,
                          float& mean_a, float& std_a,
                          float& mean_g, float& std_g) {
    float sa = 0, sg = 0;
    for (int i = 0; i < n; i++) {
        sa += mag_accel(data[i]);
        sg += mag_gyro(data[i]);
    }
    mean_a = sa / n;
    mean_g = sg / n;

    float va = 0, vg = 0;
    for (int i = 0; i < n; i++) {
        float da = mag_accel(data[i]) - mean_a;
        float dg = mag_gyro(data[i]) - mean_g;
        va += da * da;
        vg += dg * dg;
    }
    std_a = sqrtf(va / n);
    std_g = sqrtf(vg / n);
}

// --- 2. Периодичность: пик автокорреляции магнитуды ускорения ---
// Возвращает 0..1. Чем ближе к 1, тем более ритмичное движение.
static float compute_periodicity(const MPUData* data, int n) {
    if (n < 60) return 0.0f;

    // Скалярный сигнал — магнитуда ускорения
    static float sig[BUFFER_CAPACITY];
    float mean = 0;
    for (int i = 0; i < n; i++) {
        sig[i] = mag_accel(data[i]);
        mean += sig[i];
    }
    mean /= n;

    // Дисперсия сигнала (для нормализации корреляции)
    float var = 0;
    for (int i = 0; i < n; i++) {
        float d = sig[i] - mean;
        var += d * d;
    }
    var /= n;
    if (var < 1e-4f) return 0.0f;   // сигнал плоский, нечего искать

    // Лаги от 100 мс (10 сэмплов) до 1 сек (100 сэмплов)
    // Покрывает гребки от 1 до 10 Гц
    const int min_lag = 10;
    int max_lag = (n < 100) ? n / 2 : 100;

    float best = 0;
    for (int lag = min_lag; lag <= max_lag; lag++) {
        float corr = 0;
        int cnt = 0;
        for (int i = 0; i + lag < n; i++) {
            corr += (sig[i] - mean) * (sig[i + lag] - mean);
            cnt++;
        }
        corr /= (var * cnt);
        if (corr > best) best = corr;
    }
    return best;   // 0..1
}

// --- 3. Средний угол от вертикали (акселерометр) ---
static float compute_tilt(const MPUData* data, int n) {
    float sum = 0;
    for (int i = 0; i < n; i++) {
        float horiz = sqrtf(data[i].ax*data[i].ax + data[i].ay*data[i].ay);
        sum += atan2f(horiz, fabsf(data[i].az)) * 180.0f / PI;
    }
    return sum / n;
}

// --- 4. Классификация ---
static MovementPattern classify(const MovementInfo& m) {
    // Свободное падение — гравитации нет
    if (m.mean_accel < 0.3f) {
        return PATTERN_FREEFALL;
    }

    // Барахтанье: сильный разброс accel + высокое вращение
    if (m.std_accel > 0.6f && m.mean_gyro > 150.0f) {
        return PATTERN_DROWNING;
    }

    // Плавание: ритмичные гребки (высокая периодичность) + заметное движение
    if (m.periodicity > 0.5f && m.std_accel > 0.1f) {
        return PATTERN_SWIMMING;
    }

    // Мытьё рук: слабая активность, рука почти не вращается
    if (m.std_accel > 0.03f && m.std_accel < 0.6f && m.mean_gyro < 100.0f) {
        return PATTERN_WASHING_HANDS;
    }

    return PATTERN_IDLE;
}

// ==================== публичная функция ====================

MovementInfo filter_update() {
    MovementInfo info = {};

    // Забираем свежие данные с MPU в буфер
    buffer_update();
    int n = buffer_get_count();
    info.samples = n;

    // Мало данных — рано что-то решать
    if (n < 50) {
        info.pattern = PATTERN_IDLE;
        return info;
    }

    // Берём указатель на буфер ОДИН раз и передаём его во все функции
    const MPUData* data = buffer_get_array();

    compute_stats(data, n,
                  info.mean_accel, info.std_accel,
                  info.mean_gyro,  info.std_gyro);
    info.periodicity = compute_periodicity(data, n);
    info.tilt        = compute_tilt(data, n);
    info.pattern     = classify(info);

    return info;
}