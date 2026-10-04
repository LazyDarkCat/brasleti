#include "water.h"
#include "../config.h"

#define WATER_ENTER_THRESHOLD 3300
#define WATER_EXIT_THRESHOLD 3700

bool water_state = false;

bool water_init()
{
    pinMode(PIN_WATER, INPUT);

    analogReadResolution(12);
    analogSetPinAttenuation(PIN_WATER, ADC_11db);

    water_state = false;

    return true;
}

WaterData water_read()
{
    WaterData data{};

    data.raw = analogRead(PIN_WATER);

    if (!water_state && data.raw <= WATER_ENTER_THRESHOLD) {
        water_state = true;
    }

    if (water_state && data.raw >= WATER_EXIT_THRESHOLD) {
        water_state = false;
    }

    data.state = water_state
        ? WATER_CONTACT
        : WATER_DRY;

    return data;
}