#pragma once
#include <stdint.h>
#include "../sensors/mpu_filter.h"
#include "../sensors/water.h"
#include "../sensors/pulse.h"

enum class State {
    DRY,
    WET_SAFE,
    WET_DANGER,
    MANUAL_ALARM
};

// Принимает все данные с датчиков и выносит вердикт
State compute_state(const WaterData& water, const MovementInfo& m, const PulseData& pulse, bool manual_alarm, bool force_cancel);
const char* state_name(State s);