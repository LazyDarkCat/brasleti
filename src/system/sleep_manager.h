#pragma once
#include <Arduino.h>

enum class WakeReason {
    COLD_BOOT,
    TIMER,
    BUTTON
};

WakeReason sleep_get_wake_reason();
void sleep_go_to_sleep();
