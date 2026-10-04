#include "button.h"
#include "../config.h"

bool button_init()
{
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    return true;
}

bool button_is_pressed()
{
    return digitalRead(PIN_BUTTON) == LOW;
}