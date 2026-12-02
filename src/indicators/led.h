#pragma once
#include <stdint.h>
#include "../logic/logic.h"
#include "../radio/lora.h"

void led_init();
void led_update(State state, const LinkStatus& link, uint32_t muted_id);
