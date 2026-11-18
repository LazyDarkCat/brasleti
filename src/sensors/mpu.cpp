#include "mpu.h"
#include "config.h"
#include <Wire.h>

#define MPU_ADDR 0x68
#define PWR_MGMT_1 0x6B
#define ACCEL_XOUT_H 0x3B

float biasGx, biasGy, biasGz;

bool mpu_init() {
    Wire1.begin(I2C_SDA, I2C_SCL);
    Wire1.setClock(100000);
    Wire1.beginTransmission(MPU_ADDR);
    Wire1.write(PWR_MGMT_1);
    Wire1.write(0x00); // Разбудить
    Wire1.endTransmission();
    delay(100);
    return true;
}

MPUData mpu_read() {
    MPUData data = {};
    data.success = false;
    
    Wire1.beginTransmission(MPU_ADDR);
    Wire1.write(ACCEL_XOUT_H);
    Wire1.endTransmission(false);
    if (Wire1.requestFrom(MPU_ADDR, 14) != 14) return data;
    
    int16_t rawAx = Wire1.read() << 8 | Wire1.read();
    int16_t rawAy = Wire1.read() << 8 | Wire1.read();
    int16_t rawAz = Wire1.read() << 8 | Wire1.read();
    int16_t rawTemp = Wire1.read() << 8 | Wire1.read();
    int16_t rawGx = Wire1.read() << 8 | Wire1.read();
    int16_t rawGy = Wire1.read() << 8 | Wire1.read();
    int16_t rawGz = Wire1.read() << 8 | Wire1.read();
    
    data.ax = rawAx / 16384.0;
    data.ay = rawAy / 16384.0;
    data.az = rawAz / 16384.0;
    data.gx = rawGx / 131.0;
    data.gy = rawGy / 131.0;
    data.gz = rawGz / 131.0;
    data.success = true;
    return data;
}