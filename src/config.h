#pragma once

#define I2C_SDA 41
#define I2C_SCL 42

#define PIN_WATER 4
//#define PIN_LED 45
#define PIN_LED 35   // светодиод на лоре
#define PIN_BUTTON 6
#define PIN_VIBRO 5

#define PIN_VEXT 36

// Время работы до ухода в сон (10 минут)
#define SLEEP_TIMEOUT_MS (10ULL * 60 * 1000)
// Интервал пробуждения (1 минута)
#define WAKE_INTERVAL_MIN 1

// ---- LoRa (Heltec WiFi LoRa 32 V3, SX1262) ----
#define PIN_LORA_CS    8
#define PIN_LORA_DIO1  14
#define PIN_LORA_RST   12
#define PIN_LORA_BUSY  13
#define PIN_LORA_SCK   9
#define PIN_LORA_MISO  11
#define PIN_LORA_MOSI  10

// Частота и мощность
#define LORA_FREQUENCY_MHZ  868.9f
#define LORA_POWER_DBM      10