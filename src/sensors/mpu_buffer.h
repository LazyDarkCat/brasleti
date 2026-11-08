#pragma once
#include <Arduino.h>
#include "mpu.h"

#define BUFFER_CAPACITY 60

void buffer_init();
void buffer_update();
int  buffer_get_count();
bool buffer_is_full();
const MPUData* buffer_get_array();