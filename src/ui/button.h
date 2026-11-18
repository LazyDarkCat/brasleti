#pragma once
#include <Arduino.h>

bool button_init();
void button_update();
bool button_alarm();          // Твоя ручная тревога
bool button_consume_hold();   // Срабатывает один раз при удержании 5 сек
void button_clear_alarm();    // Принудительно выключает твою ручную тревогу