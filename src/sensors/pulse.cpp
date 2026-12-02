#include "pulse.h"
#include "../config.h"
#include <Arduino.h>
#include <Wire.h>
#include <MAX30105.h>

MAX30105 particleSensor;
static bool initialized = false;

bool pulse_init() {
    Wire1.begin(I2C_SDA, I2C_SCL);
    
    if (!particleSensor.begin(Wire1, I2C_SPEED_STANDARD)) {
        Serial.println("MAX30102 не найден!");
        return false;
    }
    
    // Минимальная яркость, чтобы не жрать питание
    particleSensor.setup(0x1F, 4, 2, 50, 411, 2048);
    initialized = true;
    return true;
}

PulseData pulse_read() {
    PulseData data = {false, 0}; // bpm по умолчанию 0
    if (!initialized) return data;

    long irValue = particleSensor.getIR();

    // Если ИК-сигнал выше 120000, значит кожа отражает свет -> браслет надет
    if (irValue > 120000) {
        data.is_worn = true;
    }

    // data.bpm остается равным 0
    
    return data;
}