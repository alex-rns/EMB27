# Lesson 3.7 — Mini project

[← Module 3](../)

**Board:** ESP32-S3 DevKitC-1 clone (N16R8), ESP-IDF in C (PlatformIO, `framework = espidf`)

The module 3 mini project. The lesson's homework offers a refactor of the class mini project's code (an LDR turning a
servo) and three tasks built on the rotary encoder from lesson 3.6: servo control, a safe and a calculator. This
lesson does the safe: a code entered by turning the encoder, logged on the console with `\b`, three attempts, and a
servo as the lock.

The homework's assignment, translated in full, is in the
[homework step's README](00-homework-safe-esp32/README.md#assignment).

## Steps

| # | Step | Type | What it shows |
|---|---|---|---|
| 00 | homework-safe: [esp32](00-homework-safe-esp32/) | homework | a 4-digit code safe: the KY-040 on the PCNT enters the digits (a change of direction confirms one, `\b` rewrites it in place), its button resets the entry, 3 attempts then a lock until a restart, an SG90 servo on LEDC opens; extra: an RGB LED green when open, blinking red and blue after a wrong code and without end when locked, without blocking the loop ([assignment](00-homework-safe-esp32/README.md#assignment)) |

## Working with the steps

Every `-esp32` step is an ordinary PlatformIO project on ESP-IDF, written in C: `platformio.ini`, `src/main.c`, the two
`CMakeLists.txt` the PlatformIO wizard makes for ESP-IDF, and `sdkconfig.defaults` (the full `sdkconfig.<env>` is
generated at build time and not tracked).

- **Build / Upload:** open the step's folder in VS Code (or add it to the workspace) and use the PlatformIO buttons,
  or from the terminal: `pio run -d <step-folder>`.
- **Serial Monitor:** the UART USB-C port, 115200 baud (set in `platformio.ini`).
