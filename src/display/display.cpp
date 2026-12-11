#include "display.h"
#include "../config.h"
#include <Arduino.h>
#include <U8x8lib.h>
#include <stdio.h>
#include <string.h>

namespace {
// Built-in OLED uses its own pins; external sensors use Wire1.
U8X8_SSD1306_128X64_NONAME_SW_I2C oled(18, 17, 21);
constexpr int columns = 16;
char previous[8][columns + 1] = {};

void draw_line(int row, const char* text) {
    char padded[columns + 1];
    snprintf(padded, sizeof(padded), "%-16.16s", text);
    if (strcmp(previous[row], padded) == 0) return;
    oled.drawString(0, row, padded);
    memcpy(previous[row], padded, sizeof(padded));
}
}

void display_init() {
    pinMode(PIN_VEXT, OUTPUT);
    digitalWrite(PIN_VEXT, LOW);
    delay(100);
    oled.begin();
    oled.setFont(u8x8_font_chroma48medium8_r);
    draw_line(0, "Starting...");
}

void display_update(State state, const char* water, const char* pattern,
                    bool worn, bool mpu_ok, bool pulse_ok, const LinkStatus& link,
                    const BatteryInfo& battery, bool battery_sampled) {
    char line[32];
    draw_line(0, state_name(state));
    if (link.any_alarm) {
        snprintf(line, sizeof(line), "ALARM %08lX", (unsigned long)link.alarm_from);
        draw_line(1, line);
    } else {
        draw_line(1, "Peer alarm: no");
    }
    snprintf(line, sizeof(line), "Water: %s", water);
    draw_line(2, line);
    snprintf(line, sizeof(line), "Move: %s", mpu_ok ? pattern : "MPU ERROR");
    draw_line(3, line);
    draw_line(4, !pulse_ok ? "Wear sensor ERR" : worn ? "Worn: yes" : "Worn: no");
    snprintf(line, sizeof(line), "Peers: %d/%d", link.peers_online, link.peers_total);
    draw_line(5, link.ready ? line : "LoRa ERROR");
    if (battery_sampled) {
        snprintf(line, sizeof(line), "Bat: %d%% %.2fV", battery.percentage, battery.voltage);
        draw_line(6, line);
        draw_line(7, battery.is_charging ? "Charging" : "");
    } else {
        draw_line(6, "Bat: waiting");
        draw_line(7, "");
    }
}
