#include <Arduino.h>
#include "sensors/sensors.h"

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("=== BOOT ===");
    Serial.println("Modules ready");
}

void loop() {
    // пусто, заполним позже
}
