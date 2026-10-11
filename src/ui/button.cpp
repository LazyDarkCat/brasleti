#include "button.h"
#include "../config.h"

// ---------- настройки ----------
#define CLICKS_TO_ALARM     3       // сколько кликов = тревога
#define CLICK_WINDOW_MS     1500    // за сколько мс должны уложиться клики
#define HOLD_TO_CANCEL_MS   5000    // удержание = отмена
#define DEBOUNCE_MS         40      // антидребезг

// ---------- состояние ----------
static bool manual_alarm = false;

static bool raw_pressed = false;    // последнее стабильное состояние кнопки
static bool last_read = false;      // предыдущее сырое чтение (для фронта)
static uint32_t changed_at = 0;     // когда изменилось сырое чтение (для антидребезга)

static uint32_t pressed_at = 0;     // когда началось текущее нажатие
static uint8_t clicks = 0;          // счётчик кликов
static uint32_t first_click_at = 0; // когда был первый клик в серии

bool button_init() {
    pinMode(PIN_BUTTON, INPUT_PULLUP);
    manual_alarm = false;
    raw_pressed = false;
    last_read = false;
    clicks = 0;
    return true;
}

void button_update() {
    // ---------- 1. Читаем пин и делаем антидребезг ----------
    bool reading = (digitalRead(PIN_BUTTON) == LOW);

    if (reading != last_read) {
        last_read = reading;
        changed_at = millis();
    }

    // Считаем сигнал стабильным, только если он держится DEBOUNCE_MS
    if (reading != raw_pressed && millis() - changed_at >= DEBOUNCE_MS) {
        raw_pressed = reading;

        // ---------- 2. Фронт нажатия ----------
        if (raw_pressed) {
            pressed_at = millis();

            // Если серия кликов уже "остыла" — начинаем новую
            if (clicks > 0 && millis() - first_click_at > CLICK_WINDOW_MS) {
                clicks = 0;
            }

            if (clicks == 0) first_click_at = millis();
            clicks++;

            // Достигли порога — включаем тревогу
            if (clicks >= CLICKS_TO_ALARM && !manual_alarm) {
                manual_alarm = true;
                clicks = 0;
            }
        }
    }

    // ---------- 3. Удержание для отмены ----------
    if (raw_pressed && manual_alarm && millis() - pressed_at >= HOLD_TO_CANCEL_MS) {
        manual_alarm = false;
        clicks = 0;
        // Сбрасываем raw_pressed, чтобы то же самое нажатие
        // не сработало снова как "новый клик" после отмены
        raw_pressed = false;
        last_read = false;
    }

    // ---------- 4. Сброс счётчика кликов по времени ----------
    if (!manual_alarm && clicks > 0 && millis() - first_click_at > CLICK_WINDOW_MS) {
        clicks = 0;
    }
}

bool button_alarm() {
    return manual_alarm;
}