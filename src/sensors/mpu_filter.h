#pragma once
#include "mpu_buffer.h"

enum MovementPattern {
    PATTERN_IDLE,           
    PATTERN_SWIMMING,       
    PATTERN_DROWNING        
};

struct MovementInfo {
    MovementPattern pattern;
    int   samples;
    float mean_accel;    
    float std_accel;     
    float mean_gyro;     
};

MovementInfo filter_update();