#include "button.h"
#include <Arduino.h>
#include "../config.h"

#define CLICKS_TO_ALARM     3       
#define CLICK_WINDOW_MS     1500    
#define HOLD_TO_CANCEL_MS   5000    
#define DEBOUNCE_MS         40      

static bool manual_alarm = false;
static bool raw_pressed = false;
static bool last_read = false;
static uint32_t changed_at = 0;
static uint32_t pressed_at = 0;
static uint8_t clicks = 0;
static uint32_t first_click_at = 0;
static bool hold_consumed = false; // Флаг, чтобы удержание сработало только раз

bool button_init() {
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    manual_alarm = false;
    raw_pressed = false;
    last_read = false;
    clicks = 0;
    hold_consumed = false;
    return true;
}

void button_update() {
    uint32_t now = millis();
    bool reading = (digitalRead(PIN_BUTTON) == LOW);

    if (reading != last_read) {
        last_read = reading;
        changed_at = now;
    }

    if (reading != raw_pressed && now - changed_at >= DEBOUNCE_MS) {
        raw_pressed = reading;

        if (raw_pressed) {
            pressed_at = now; 
            hold_consumed = false; // Сбрасываем при новом нажатии

            if (clicks > 0 && now - first_click_at > CLICK_WINDOW_MS) clicks = 0;
            if (clicks == 0) first_click_at = now;
            clicks++;

            if (clicks >= CLICKS_TO_ALARM && !manual_alarm) {
                manual_alarm = true;
                clicks = 0;
            }
        }
    }

    if (!manual_alarm && clicks > 0 && now - first_click_at > CLICK_WINDOW_MS) {
        clicks = 0;
    }
}

bool button_alarm() {
    return manual_alarm;
}

bool button_consume_hold() {
    // Если кнопка зажата 5 секунд и мы еще не отдавали этот сигнал
    if (raw_pressed && (millis() - pressed_at >= HOLD_TO_CANCEL_MS)) {
        if (!hold_consumed) {
            hold_consumed = true;
            return true;
        }
    }
    return false;
}

void button_clear_alarm() {
    manual_alarm = false;
    clicks = 0;
}