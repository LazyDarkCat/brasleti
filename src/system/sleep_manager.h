#pragma once
#include <Arduino.h>

// Причины, по которым браслет проснулся
enum class WakeReason {
    COLD_BOOT,   // Включили питание (воткнули USB)
    TIMER,       // Проснулись по будильнику (раз в минуту)
    BUTTON       // Проснулись от нажатия кнопки
};

// Возвращает причину пробуждения
WakeReason sleep_get_wake_reason();

// Отправляет плату в глубокий сон на 1 минуту
void sleep_go_to_sleep();

// Еле заметное мигание белым светодиодом (Heartbeat) раз в 5 секунд
void sleep_blink_heartbeat();