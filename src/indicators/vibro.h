#pragma once
#include <stdint.h>
#include "../logic/logic.h"
#include "../radio/lora.h"

void vibro_init();
void vibro_update(State state, const LinkStatus& link, uint32_t muted_id);
