#include "mpu.h"
#include "config.h"
#include <Wire.h>

#define MPU_ADDR 0x68
#define PWR_MGMT_1 0x6B
#define ACCEL_XOUT_H 0x3B

float biasGx;
float biasGy;
float biasGz;

static bool mpu_reconnect() {
    delay(75); // ждем немного чтобы еще раз проверить связь

    Wire1.beginTransmission(MPU_ADDR);
    Wire1.write(ACCEL_XOUT_H);
    Wire1.endTransmission(false);

    return Wire1.requestFrom(MPU_ADDR, 14) == 14;
}

MPUData mpu_read() {
    MPUData data = {};
    data.success = false;
    
    Wire1.beginTransmission(MPU_ADDR);
    Wire1.write(ACCEL_XOUT_H);
    Wire1.endTransmission(false);

    int received = Wire1.requestFrom(MPU_ADDR, 14);
    if (received != 14) {  // mpu не ответила
        if (!mpu_reconnect()) return data;

        Wire1.beginTransmission(MPU_ADDR);  // если прошло сюда связь восстановилась
        Wire1.write(ACCEL_XOUT_H);
        Wire1.endTransmission(false);
        received = Wire1.requestFrom(MPU_ADDR, 14);
        if (received != 14) return data;
    }
    
    int16_t rawAx = Wire1.read() << 8;
    rawAx |= Wire1.read();
    int16_t rawAy = Wire1.read() << 8;
    rawAy |= Wire1.read();
    int16_t rawAz = Wire1.read() << 8;
    rawAz |= Wire1.read();
    int16_t rawTemp = Wire1.read() << 8;
    rawTemp |= Wire1.read();
    int16_t rawGx = Wire1.read() << 8;
    rawGx |= Wire1.read();
    int16_t rawGy = Wire1.read() << 8;
    rawGy |= Wire1.read();
    int16_t rawGz = Wire1.read() << 8;
    rawGz |= Wire1.read();
    
    data.ax = rawAx / 16384.0;
    data.ay = rawAy / 16384.0;
    data.az = rawAz / 16384.0;
    data.gx = rawGx / 131.0 - biasGx;
    data.gy = rawGy / 131.0 - biasGy;
    data.gz = rawGz / 131.0 - biasGz;
    data.temp = rawTemp / 340.0 + 36.53; // формула из даташита
    data.success = true;
    
    return data;
}

bool mpu_init() { 
    Wire1.begin(I2C_SDA, I2C_SCL);
    Wire1.setClock(100000);
    Wire1.setTimeOut(50);

    Wire1.beginTransmission(MPU_ADDR);
    Wire1.write(PWR_MGMT_1);
    Wire1.write(0x00);
    Wire1.endTransmission();
    delay(100);

    // быстрая проверка отвечает ли MPU вообще
    Wire1.beginTransmission(MPU_ADDR);
    Wire1.write(ACCEL_XOUT_H);
    Wire1.endTransmission(false);
    if (Wire1.requestFrom(MPU_ADDR, 14) != 14) {
        Serial.println("MPU: not found");
        return false;
    }

    // калибровка мпу
    const int samples = 500;
    float sumGx = 0, sumGy = 0, sumGz = 0;
    biasGx = 0; biasGy = 0; biasGz = 0;
    int good = 0;

    for (int i = 0; i < samples; i++) {
        MPUData d = mpu_read();
        if (d.success) {
            sumGx += d.gx; sumGy += d.gy; sumGz += d.gz;
            good++;
        }
        delay(1);
    }

    if (good < 100) {
        return false;
    }

    biasGx = sumGx / good;
    biasGy = sumGy / good;
    biasGz = sumGz / good;

    return true;
}

// void loop() {  // тут пока костыль чтобы он забил если MPU отпал и пытался снова, потому что я не паял еще
//     MPUData d = readMPU();

//     if (!d.succes) {
//         while (1) {
//             delay(100);
//             Serial.println("датчик отпал");
//         }
//     }

//     unsigned long now = micros();
//     float dt = (now - lastTime) / 1000000.0; // в секундах
//     lastTime = now;

//     if (fabs(d.gx) < 1.0) d.gx = 0;
//     if (fabs(d.gy) < 1.0) d.gy = 0;
//     if (fabs(d.gz) < 1.0) d.gz = 0;

//     // угол из акселерометра
//     float accelRoll = atan2(d.ay, d.az) * 180.0 / PI;
//     float accelPitch = atan2(-d.ax, sqrt(d.ay*d.ay + d.az*d.az)) * 180.0 / PI;

//     // комплементарный фильтр
//     const float ALPHA = 0.92;
//     angleRoll = ALPHA * (angleRoll + d.gx * dt) + (1 - ALPHA) * accelRoll;
//     anglePitch = ALPHA * (anglePitch + d.gy * dt) + (1 - ALPHA) * accelPitch;

//     // вывод
//     Serial.print("Roll: "); Serial.print(angleRoll);
//     Serial.print(" | Pitch: "); Serial.print(anglePitch);
//     Serial.println();
    
//     delay(10);
// }
