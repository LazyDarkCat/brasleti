#include "battery.h"
#include "../config.h"
#include <Arduino.h>

#define BAT_ADC_PIN    1    // GPIO 1
#define BAT_CTRL_PIN   37   // GPIO 37
#define ADC_MULTIPLIER 5.42 // Коэффициент делителя Heltec V3 (может потребовать калибровки)

void battery_init() {
    pinMode(BAT_CTRL_PIN, OUTPUT);
    digitalWrite(BAT_CTRL_PIN, HIGH); // Выключаем делитель для экономии
    
    analogReadResolution(12);
    analogSetPinAttenuation(BAT_ADC_PIN, ADC_11db);
}

BatteryInfo battery_read() {
    BatteryInfo info = {0.0f, 0, false};

    // 1. Включаем делитель и ждем стабилизации
    digitalWrite(BAT_CTRL_PIN, LOW); 
    delay(10);

    // 2. Читаем АЦП (усредняем 10 раз)
    uint32_t raw = 0;
    for (int i = 0; i < 10; i++) {
        raw += analogRead(BAT_ADC_PIN);
        delay(2);
    }
    raw /= 10;

    // 3. Выключаем делитель
    digitalWrite(BAT_CTRL_PIN, HIGH);

    // 4. Считаем напряжение
    info.voltage = (raw / 4095.0f) * 3.3f * ADC_MULTIPLIER;

    // 5. Считаем проценты (линейная интерполяция от 3.4В до 4.2В)
    float pct = (info.voltage - 3.4f) / (4.2f - 3.4f) * 100.0f;
    if (pct > 100.0f) pct = 100.0f;
    if (pct < 0.0f)   pct = 0.0f;
    info.percentage = (int)pct;

    // 6. Определяем зарядку
    // Если напряжение выше 4.15В — считаем, что подключен USB (идет зарядка или уже заряжен)
    if (info.voltage > 4.15f) {
        info.is_charging = true;
    }

    return info;
}