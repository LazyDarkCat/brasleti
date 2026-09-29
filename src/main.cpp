#include <Arduino.h>
#include "sensors/sensors.h"
#include "display/display.h"

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== BOOT ===");
    Serial.println(displayInit() ? "OLED ready (0x3C)" : "OLED not detected");
    Serial.println("Modules ready");
}

void loop() {
    displayUpdate();
    delay(10);
}
