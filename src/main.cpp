#include <Arduino.h>

#include "config.h"
#include "sensors/sensors.h"
#include "ui/button.h"

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("=== BUTTON + WATER TEST ===");

    if (!mpu_init()) {
        Serial.println("MPU INIT FAILED");
        while (true) {}
    }
    buffer_init();

    if (!water_init()) {
        Serial.println("WATER INIT FAILED");
        while (true) {}
    }

    if (!button_init()) {
        Serial.println("BUTTON INIT FAILED");
        while (true) {}
    }

    Serial.println("READY");
}

void loop()
{
    WaterData water = water_read();

    Serial.print("WATER RAW: ");
    Serial.print(water.raw);

    Serial.print(" | STATE: ");
    Serial.print(
        water.state == WATER_CONTACT ? "WATER" : "DRY"
    );

    Serial.print(" | BUTTON: ");
    Serial.println(
        button_is_pressed() ? "PRESSED" : "RELEASED"
    );

    MovementInfo m = filter_update();

    // Название паттерна строкой
    const char* pattern_name;
    switch (m.pattern) {
        case PATTERN_IDLE:          pattern_name = "IDLE";          break;
        case PATTERN_FREEFALL:      pattern_name = "FREEFALL";      break;
        case PATTERN_SWIMMING:      pattern_name = "SWIMMING";      break;
        case PATTERN_DROWNING:      pattern_name = "DROWNING";      break;
        case PATTERN_WASHING_HANDS: pattern_name = "WASHING_HANDS"; break;
        default:                    pattern_name = "UNKNOWN";       break;
    }

    Serial.printf(
        "n=%d  pat=%-14s  a=%.2f±%.2f  g=%.0f±%.0f  per=%.2f  tilt=%.0f\n",
        m.samples,
        pattern_name,
        m.mean_accel, m.std_accel,
        m.mean_gyro,  m.std_gyro,
        m.periodicity,
        m.tilt
    );

    delay(200);


}