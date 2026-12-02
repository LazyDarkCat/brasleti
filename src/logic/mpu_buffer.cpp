#include "mpu_buffer.h"
#include <Arduino.h>
#include <string.h>

static MPUData data_array[BUFFER_CAPACITY];
static int count = 0;
static unsigned long last_ms = 0;

#define STALE_THRESHOLD_MS 500

void buffer_init() {
    count = 0;
    last_ms = millis();
}

void buffer_update() {
    unsigned long now = millis();
    unsigned long elapsed = now - last_ms;

    // Считаем, сколько сэмплов устарели с последнего вызова, и выкидываем их из буфера.
    if (elapsed > STALE_THRESHOLD_MS) {
        int stale = elapsed / 10;   // 10 мс на кадр
        if (stale >= count) {
            count = 0;              // всё устарело
        } else {
            // Сдвигаем: удаляем первые `stale` сэмплов
            memmove(&data_array[0],
                    &data_array[stale],
                    sizeof(MPUData) * (count - stale));
            count -= stale;
        }
    }

    // Читаем свежий кадр
    MPUData d = mpu_read();
    if (!d.success) return;

    last_ms = now;

    if (count < BUFFER_CAPACITY) {
        data_array[count] = d;
        count++;
    } else {
        // Буфер полон — сдвигаем влево на 1 и пишем в конец
        memmove(&data_array[0],
                &data_array[1],
                sizeof(MPUData) * (BUFFER_CAPACITY - 1));
        data_array[BUFFER_CAPACITY - 1] = d;
    }
}

int  buffer_get_count() { return count; }
bool buffer_is_full()   { return count == BUFFER_CAPACITY; }

const MPUData* buffer_get_array() {
    return data_array;   // всегда [0] = самый старый, [count-1] = самый свежий
}
