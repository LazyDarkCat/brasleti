#include "display.h"
#include <U8g2lib.h>
#include <Wire.h>

namespace {
U8G2_SSD1306_128X64_NONAME_F_HW_I2C oled(U8G2_R0, RST_OLED, SCL_OLED, SDA_OLED);
bool ready = false;
uint32_t lastUpdate = 0;
}

bool displayInit() {
    // Heltec V3: external power (including OLED) is active low.
    pinMode(Vext, OUTPUT);
    digitalWrite(Vext, LOW);
    delay(100);
    oled.begin();
    Wire.beginTransmission(0x3C);
    ready = Wire.endTransmission() == 0;
    if (ready) {
        oled.setContrast(128);
        oled.setFont(u8g2_font_6x10_tf);
        displayUpdate();
    }
    return ready;
}

void displayUpdate() {
    if (!ready) return;
    const uint32_t now = millis();
    if (lastUpdate != 0 && now - lastUpdate < 1000) return;
    lastUpdate = now;
    const uint32_t seconds = now / 1000;
    char line[32];

    oled.clearBuffer();
    oled.drawStr(0, 10, "HELTEC LoRa 32 V3.2");
    oled.drawHLine(0, 13, 128);
    oled.drawStr(0, 25, "Firmware running");
    snprintf(line, sizeof(line), "Up: %lu:%02lu:%02lu",
             (unsigned long)(seconds / 3600),
             (unsigned long)(seconds / 60 % 60),
             (unsigned long)(seconds % 60));
    oled.drawStr(0, 37, line);
    snprintf(line, sizeof(line), "Free RAM: %lu KB", (unsigned long)(ESP.getFreeHeap() / 1024));
    oled.drawStr(0, 49, line);
    oled.drawStr(0, 61, "LoRa: not started");
    oled.sendBuffer();
}
