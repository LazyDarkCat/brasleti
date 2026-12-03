#include "battery.h"
#include "../config.h"
#include <Arduino.h>

#define BAT_ADC_PIN    1    // GPIO 1
#define BAT_CTRL_PIN   37   // GPIO 37
#define ADC_MULTIPLIER 5.42 

void battery_init() {
    pinMode(BAT_CTRL_PIN, OUTPUT);
    // МЕНЯЕМ ЛОГИКУ: возможно, для отключения нужен LOW
    digitalWrite(BAT_CTRL_PIN, LOW); 
    
    analogReadResolution(12);
    analogSetPinAttenuation(BAT_ADC_PIN, ADC_11db);
}

BatteryInfo battery_read() {
    BatteryInfo info = {0.0f, 0, false};

    // ВКЛЮЧАЕМ ДЕЛИТЕЛЬ (подаем HIGH)
    digitalWrite(BAT_CTRL_PIN, HIGH); 
    delay(10);

    uint32_t raw = 0;
    for (int i = 0; i < 10; i++) {
        raw += analogRead(BAT_ADC_PIN);
        delay(2);
    }
    raw /= 10;
    
    // ВЫКЛЮЧАЕМ ДЕЛИТЕЛЬ (подаем LOW)
    digitalWrite(BAT_CTRL_PIN, LOW);

    // ВЫВОДИМ СЫРЫЕ ДАННЫЕ (чтобы понять, видит ли плата хоть что-то)
    // Serial.printf("BAT_RAW_ADC: %d\n", raw);

    info.voltage = (raw / 4095.0f) * 3.3f * ADC_MULTIPLIER;

    float pct = (info.voltage - 3.4f) / (4.2f - 3.4f) * 100.0f;
    if (pct > 100.0f) pct = 100.0f;
    if (pct < 0.0f)   pct = 0.0f;
    info.percentage = (int)pct;

    if (info.voltage > 4.15f) {
        info.is_charging = true;
    }

    return info;
}