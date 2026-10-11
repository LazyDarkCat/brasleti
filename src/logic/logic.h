#pragma once
#include <stdint.h>
#include "../sensors/mpu_filter.h"

enum class State {
    DRY,
    WET_SAFE,
    WET_DANGER,
    MANUAL_ALARM
};

State compute_state(bool wet, const MovementInfo& m, bool manual_alarm);
const char* state_name(State s);
