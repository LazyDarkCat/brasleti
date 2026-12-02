#include "mpu.h"
#include "../config.h"
#include <Arduino.h>
#include <math.h>
#include <Wire.h>
#include <Adafruit_BNO055.h>

// Датчик на шине Wire1 (41, 42)
Adafruit_BNO055 bno = Adafruit_BNO055(55, 0x28, &Wire1);

bool mpu_init() {
    Wire1.begin(I2C_SDA, I2C_SCL);
    Wire1.setClock(100000); 
    
    // ДАЕМ ЧИПУ BNO055 ВРЕМЯ НА ЗАГРУЗКУ (убирает спам ошибок)
    delay(800); 

    Serial.println("Проверка BNO055...");
    if (!bno.begin()) {
        Serial.println("ОШИБКА: BNO055 не найден!");
        return false;
    }
    
    delay(50); 
    bno.setExtCrystalUse(true); 
    Serial.println("BNO055 УСПЕШНО ЗАПУЩЕН!");
    return true;
}

MPUData mpu_read() {
    MPUData data = {};
    
    imu::Vector<3> accel = bno.getVector(Adafruit_BNO055::VECTOR_LINEARACCEL);
    imu::Vector<3> gyro = bno.getVector(Adafruit_BNO055::VECTOR_GYROSCOPE);

    // Защита от зависания шины
    if (isnan(accel.x()) || isnan(gyro.x())) {
        data.success = false;
        return data;
    }

    // Ускорение: м/с^2 -> g
    data.ax = accel.x() / 9.80665;
    data.ay = accel.y() / 9.80665;
    data.az = accel.z() / 9.80665;

    // Гироскоп: рад/с -> градусы/с
    data.gx = gyro.x() * 180.0 / PI;
    data.gy = gyro.y() * 180.0 / PI;
    data.gz = gyro.z() * 180.0 / PI;
    data.temp = 25.0; // Заглушка

    data.success = true;
    return data;
}