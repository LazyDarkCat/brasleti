# brasleti

## Структура проекта

```
brasleti/
├── platformio.ini              # конфиг PlatformIO (плата, библиотеки)
├── README.md
└── src/
    ├── main.cpp                # setup() и loop() — только связка модулей
    ├── config.h                # все константы: пины, тайминги, ID, параметры LoRa
    │
    ├── sensors/                # всё про датчики
    │   ├── sensors.h           # зонтичный заголовок
    │   ├── water.h
    │   ├── water.cpp           # датчик воды (analogRead + гистерезис)
    │   ├── mpu.h
    │   ├── mpu.cpp             # чтение MPU6050 по I2C
    │   ├── mpu_filter.h
    │   └── mpu_filter.cpp      # EMA, motion, rotation, tilt, jerk
    │
    ├── radio/                  # всё про обмен пакетами с другими браслетами
    │   ├── radio.h             # зонтичный заголовок
    │   ├── lora.h
    │   ├── lora.cpp            # обёртка над RadioLib: init, send, receive
    │   ├── protocol.h
    │   ├── protocol.cpp        # структура Packet, CRC, типы пакетов
    │   ├── sosedi.h
    │   └── sosedi.cpp          # таблица соседей, heartbeat, детект пропажи
    │
    ├── display/                # OLED
    │   ├── display.h
    │   └── display.cpp         # инициализация и отрисовка статуса
    │
    └── ui/                     # пользовательский интерфейс
        ├── ui.h                # зонтичный заголовок
        ├── button.h
        ├── button.cpp          # антидребезг, короткое/долгое нажатие
        ├── alarm.h
        └── alarm.cpp           # triggerAlarm, cancelAlarm, мьют
```
