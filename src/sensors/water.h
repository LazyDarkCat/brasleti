#pragma once


enum WaterState {
    WATER_DRY,
    WATER_CONTACT
};

struct WaterData {
    int raw;
    WaterState state;
    bool is_salt;  // true = соленая (опасная), false = пресная или сухо
};

bool water_init();
WaterData water_read();