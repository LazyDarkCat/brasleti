#include "water.h"
#include <Arduino.h>
#include "../config.h"

#define EXCITATION_PIN 7
#define PERIOD_MS      1000
#define SAMPLE_COUNT   8

#define CONTACT_ENTER_RAW 400  // Порог входа
#define CONTACT_EXIT_RAW  200  // Порог выхода
#define SALT_THRESHOLD    1500 // Всё, что выше — морская вода

static WaterData cached = {0, WATER_DRY, false};
static bool initialized = false;
static uint32_t lastMeasurement = 0;

bool water_init() {
    digitalWrite(EXCITATION_PIN, LOW);
    pinMode(EXCITATION_PIN, OUTPUT);
    pinMode(PIN_WATER, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_WATER, ADC_11db);
    
    cached = {0, WATER_DRY, false};
    lastMeasurement = millis() - PERIOD_MS;
    initialized = true;
    return true;
}

WaterData water_read() {
    if (!initialized) return cached;
    
    const uint32_t now = millis();
    if (now - lastMeasurement < PERIOD_MS) return cached;
    lastMeasurement = now;

    digitalWrite(EXCITATION_PIN, HIGH);
    delay(2);
    analogRead(PIN_WATER); 
    
    uint32_t rawTotal = 0;
    for (uint8_t i = 0; i < SAMPLE_COUNT; ++i) {
        rawTotal += analogRead(PIN_WATER);
    }
    digitalWrite(EXCITATION_PIN, LOW);

    cached.raw = rawTotal / SAMPLE_COUNT;

    // Гистерезис для определения факта контакта
    if (cached.state == WATER_DRY && cached.raw >= CONTACT_ENTER_RAW) {
        cached.state = WATER_CONTACT;
    } 
    else if (cached.state == WATER_CONTACT && cached.raw <= CONTACT_EXIT_RAW) {
        cached.state = WATER_DRY;
    }

    // Определяем соленость только если мы реально в воде
    if (cached.state == WATER_CONTACT) {
        cached.is_salt = (cached.raw >= SALT_THRESHOLD);
    } else {
        cached.is_salt = false;
    }

    return cached;
}