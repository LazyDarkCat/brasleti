#include <Arduino.h>
#include "indicators/led.h"

#define PIN_BUTTON 6

void setup()
{
    Serial.begin(115200);
    delay(1000);

    pinMode(PIN_BUTTON, INPUT_PULLUP);
    led_init();

    Serial.println("BUTTON TEST");
}

void loop()
{
    Serial.print("GPIO6 = ");
    Serial.println(digitalRead(PIN_BUTTON));

    delay(200);
}
