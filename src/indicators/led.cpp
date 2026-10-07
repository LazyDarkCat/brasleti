#include "led.h"

#include <Arduino.h>
#include <Ticker.h>
#include "config.h"

namespace {
constexpr uint32_t BLINK_INTERVAL_MS = 500;
Ticker blink_timer;
bool led_on = false;

void toggle_led()
{
    led_on = !led_on;
    digitalWrite(PIN_LED, led_on ? HIGH : LOW);
}
}

void led_init()
{
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, LOW);
    blink_timer.attach_ms(BLINK_INTERVAL_MS, toggle_led);
}
