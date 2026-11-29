# Lesson 3.6 — Counting a motor's turns or a wheel's position with an encoder

[← Module 3](../)

**Boards:** WeAct Black Pill (STM32F411CEU6), STM32CubeIDE, HAL · ESP32-S3 DevKitC-1 clone (N16R8), ESP-IDF in C
(PlatformIO, `framework = espidf`)

An incremental encoder gives two square waves, A and B, a quarter cycle apart. The order of their edges gives the
direction, and their count gives the position. Speed is the count's change over time. A timer in encoder mode
decodes both lines in hardware, so the CPU only reads a counter now and then.

The homework's assignment, translated in full, is in the
[homework step's README](01-homework-encoder-pcnt-esp32/README.md#assignment).

## Steps

| # | Step | Type | What it shows |
|---|---|---|---|
| 00 | lecture-encoder: [stm32](00-lecture-encoder-stm32/) | lecture | TIM3 in encoder mode TI12 (X4) on PA6/PA7 counts a KY-040's steps in hardware. Every 100 ms the code turns the count into position, direction, angle, RPM (raw and smoothed) and distance for the debugger's Live Expressions |
| 01 | homework-encoder-pcnt: [esp32](01-homework-encoder-pcnt-esp32/) | homework | the same KY-040 on the ESP32-S3's pulse counter: two PCNT channels decode A/B in X4 (4 counts per click) behind a 10 µs glitch filter, GPIO 4 and 5; the click number and the direction are printed when they change; why X4 survives the bounce that X2 miscounts ([assignment](01-homework-encoder-pcnt-esp32/README.md#assignment)) |

## Working with the steps

Every `-esp32` step is an ordinary PlatformIO project on ESP-IDF, written in C: `platformio.ini`, `src/main.c`, the two
`CMakeLists.txt` the PlatformIO wizard makes for ESP-IDF, and `sdkconfig.defaults` (the full `sdkconfig.<env>` is
generated at build time and not tracked).

- **Build / Upload:** open the step's folder in VS Code (or add it to the workspace) and use the PlatformIO buttons,
  or from the terminal: `pio run -d <step-folder>`.
- **Serial Monitor:** the UART USB-C port, 115200 baud (set in `platformio.ini`).

Every `-stm32` step is an STM32CubeIDE project: open it with File → Open Projects from File System, build with the
hammer, flash or debug with Run → Debug As → STM32 C/C++ Application and the ST-Link connected.
