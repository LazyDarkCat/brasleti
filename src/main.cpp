#include <Arduino.h>

#include "config.h"
#include "sensors/sensors.h"
#include "ui/button.h"

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("=== MPU TEST ===");

    if (!mpu_init()) {
        Serial.println("MPU INIT FAILED");
        while (true) delay(1000);
    }

    Serial.println("MPU: OK");
}

void loop() {
    MPUData d = mpu_read();

    if (!d.success) {
        Serial.println("read failed");
        delay(200);
        return;
    }

    Serial.printf(
        "a=(%.2f, %.2f, %.2f) g  |  g=(%.1f, %.1f, %.1f) °/s  |  t=%.1f°C\n",
        d.ax, d.ay, d.az,
        d.gx, d.gy, d.gz,
        d.temp
    );

    delay(100);
}