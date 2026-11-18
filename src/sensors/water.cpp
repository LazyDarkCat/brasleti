#include "water.h"
#include "../config.h"

#define WATER_ENTER_THRESHOLD 2500
#define WATER_EXIT_THRESHOLD 3700

static bool water_state = false;

bool water_init() {
    pinMode(PIN_WATER, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_WATER, ADC_11db);
    return true;
}

WaterData water_read() {
    WaterData data{};
    data.raw = analogRead(PIN_WATER);

    if (!water_state && data.raw <= WATER_ENTER_THRESHOLD) water_state = true;
    if (water_state && data.raw >= WATER_EXIT_THRESHOLD) water_state = false;

    data.state = water_state ? WATER_CONTACT : WATER_DRY;
    
    // В старом прототипе просто игнорируем деление на пресную/соленую
    data.is_salt = true; // <--- ВАЖНО: всегда считаем воду опасной

    return data;
}