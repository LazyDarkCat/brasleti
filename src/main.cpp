#include <Arduino.h>

#include "config.h"
#include "sensors/sensors.h"
#include "ui/button.h"

void setup()
{
    Serial.begin(115200);
    delay(1000);

    Serial.println("=== BUTTON + WATER TEST ===");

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

    delay(200);
}