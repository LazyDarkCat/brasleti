#pragma once

#include "../radio/lora.h"
#include "../sensors/battery.h"

void display_init();
void display_update(State state, const char* water, const char* pattern,
                    bool worn, bool mpu_ok, bool pulse_ok, const LinkStatus& link,
                    const BatteryInfo& battery, bool battery_sampled);
