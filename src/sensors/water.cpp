#include "water.h"
#include "../config.h"

namespace {
// GPIO7 -> electrode A -> water -> electrode B -> GPIO4.
// Electrode B also connects to GND through 4.7 kOhm.
constexpr uint8_t EXCITATION_PIN = 7;
constexpr uint32_t PERIOD_MS = 1000;
constexpr uint8_t SAMPLE_COUNT = 8;
// Provisional contact thresholds only; calibrate using dry/wet recordings.
// With this pull-down circuit, conductivity makes the reading INCREASE.
constexpr int CONTACT_ENTER_RAW = 200;
constexpr int CONTACT_EXIT_RAW = 100;
WaterData cached = {0, WATER_DRY};
bool initialized = false;
uint32_t lastMeasurement = 0;
}

bool water_init() {
    digitalWrite(EXCITATION_PIN, LOW);
    pinMode(EXCITATION_PIN, OUTPUT);
    pinMode(PIN_WATER, INPUT);
    analogReadResolution(12);
    analogSetPinAttenuation(PIN_WATER, ADC_11db);
    cached = {0, WATER_DRY};
    lastMeasurement = millis() - PERIOD_MS;
    initialized = true;
    return true;
}

WaterData water_read() {
    if (!initialized) return cached;
    const uint32_t now = millis();
    if (now - lastMeasurement < PERIOD_MS) return cached;
    lastMeasurement = now;

    // Brief excitation reduces DC exposure/corrosion, but does not eliminate it.
    digitalWrite(EXCITATION_PIN, HIGH);
    delay(2);
    analogRead(PIN_WATER); // Discard the first conversion after switching.
    uint32_t rawTotal = 0, mvTotal = 0;
    int rawMin = 4095, rawMax = 0;
    for (uint8_t i = 0; i < SAMPLE_COUNT; ++i) {
        const int raw = analogRead(PIN_WATER);
        rawTotal += raw;
        mvTotal += analogReadMilliVolts(PIN_WATER);
        if (raw < rawMin) rawMin = raw;
        if (raw > rawMax) rawMax = raw;
    }
    digitalWrite(EXCITATION_PIN, LOW);

    cached.raw = (rawTotal + SAMPLE_COUNT / 2) / SAMPLE_COUNT;
    const uint32_t mv = (mvTotal + SAMPLE_COUNT / 2) / SAMPLE_COUNT;
    if (cached.state == WATER_DRY && cached.raw >= CONTACT_ENTER_RAW)
        cached.state = WATER_CONTACT;
    else if (cached.state == WATER_CONTACT && cached.raw <= CONTACT_EXIT_RAW)
        cached.state = WATER_DRY;

    // Do not label water fresh/salt without calibration for electrode geometry.
    // Near full scale, different conductivities cannot be resolved by this ADC.
    Serial.printf("WATER_SAMPLE t=%lu RAW=%d mV=%lu min=%d max=%d contact=%s range=%s type=UNCALIBRATED\n",
        static_cast<unsigned long>(now), cached.raw,
        static_cast<unsigned long>(mv), rawMin, rawMax,
        cached.state == WATER_CONTACT ? "WET" : "DRY",
        rawMax >= 4090 ? "NEAR_LIMIT" : "OK");
    return cached;
}
