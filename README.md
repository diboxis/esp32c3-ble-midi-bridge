# ESP32-C3 BLE-MIDI Bridge

[![Build firmware](https://github.com/diboxis/esp32c3-ble-midi-bridge/actions/workflows/build.yml/badge.svg)](https://github.com/diboxis/esp32c3-ble-midi-bridge/actions/workflows/build.yml)

Двусторонний прозрачный мост между MIDI DIN-5 (UART, 31250 бод) и Bluetooth LE MIDI
для ESP32-C3 (в том числе ESP32-C3 SuperMini). Библиотеки: Control Surface + NimBLE.

- Note On/Off, CC, Pitch Bend, Program Change, SysEx, Clock и прочие real-time.
- BLE Peripheral с именем **ESP32-C3 MIDI Bridge**.
- Логи идут по встроенному USB CDC.

## Пины

| Сигнал   | GPIO | Константа     |
|----------|------|---------------|
| MIDI IN  | 20   | `MIDI_RX_PIN` |
| MIDI OUT | 21   | `MIDI_TX_PIN` |
| LED      | 8    | `LED_PIN` (активный уровень LOW) |

Константы находятся в начале `src/main.cpp`. LED отключается через
`#define ENABLE_STATUS_LED 0`. Медленное мигание: ждём BLE. Короткие вспышки: идут MIDI-данные.

> GPIO21 при сбросе выводит лог загрузчика ROM (115200 бод). Подключённый синтезатор
> может получить несколько «мусорных» байт в момент включения. Если это мешает,
> перенесите TX на другой свободный пин (например, GPIO10).

## Схема

### MIDI IN (6N138)

```
DIN-5 (IN)                        6N138
  pin 4 ──[220 Ом]──────┬──────── 2 (анод)       8 (VCC) ── 5V
                        │ катод 1N4148           7 (VB)  ──[4.7–10 кОм]── GND
                        ▲ 1N4148                 6 (OUT) ──┬── GPIO20 (RX)
                        │ анод                             └──[470 Ом–1 кОм]── 3V3
  pin 5 ────────────────┴──────── 3 (катод)      5 (GND) ── GND
  pin 2  не подключать
```

Между выводами 8 и 5 поставьте конденсатор 100 нФ.

**6N137:** выводы 2, 3, 5, 6, 8 подключаются так же; резистор на выводе 7 **не ставится**
(это вход Enable, его можно оставить свободным).

**Питание оптопары.** 6N137 по даташиту рассчитана на 4.5–5.5 В, поэтому VCC берите
с пина 5V. Подтяжка выхода при этом остаётся к **3.3 В** (выход с открытым коллектором),
так что на GPIO не попадёт 5 В. 6N138 от 3.3 В часто работает, но 5 В надёжнее.

### MIDI OUT (3.3 В, по MIDI CA-033)

```
3V3 ──────────[33 Ом]────── DIN pin 4
GPIO21 (TX) ──[10 Ом]────── DIN pin 5
GND ─────────────────────── DIN pin 2 (экран)
```

Номера выводов DIN-5 смотрите по маркировке на разъёме: по кругу они идут в порядке 1-4-2-5-3.

## Прошивка готового `merged-firmware.bin`

Где взять:
- [Releases](https://github.com/diboxis/esp32c3-ble-midi-bridge/releases) (для тегов `v*`);
- [Actions](https://github.com/diboxis/esp32c3-ble-midi-bridge/actions) → последний успешный запуск →
  артефакт `firmware` (нужен вход в GitHub).

Если порт не появляется: зажмите **BOOT**, нажмите и отпустите **RESET** (или подключите USB),
затем отпустите BOOT.

### Через браузер (Chrome / Edge)

1. Откройте [Adafruit ESPTool](https://adafruit.github.io/Adafruit_WebSerial_ESPTool/)
   или [esptool-js от Espressif](https://espressif.github.io/esptool-js/).
2. Подключитесь к плате (скорость 460800).
3. Укажите адрес `0x0`, выберите `merged-firmware.bin`, нажмите Program.
4. Нажмите RESET.

### Через esptool.py

```bash
pip install "esptool<5"
esptool.py --chip esp32c3 --port /dev/ttyACM0 --baud 460800 write_flash 0x0 merged-firmware.bin
```

В Windows вместо `/dev/ttyACM0` укажите `COM3` (или ваш порт).

## Подключение по BLE

- **macOS:** «Настройка Audio-MIDI» → Студия MIDI → Bluetooth → Connect.
- **iOS:** из настроек Bluetooth-MIDI внутри музыкального приложения (не из системных настроек).
- **Android:** через приложение с поддержкой BLE-MIDI.
- **Windows:** нужна программа или служба с поддержкой BLE-MIDI (например, MIDIberry + loopMIDI).

## Сборка из исходников

```bash
pio run                 # сборка
pio run -t upload       # прошивка по USB
```

## Выпуск релиза

Releases → Draft a new release → создайте новый тег `v1.0` на ветке `main` → Publish.
Workflow соберёт прошивку и прикрепит `merged-firmware.bin` к релизу.
