# 01 — Homework: SPI request/response, the ESP32 slave

[← Lesson 4.5](../)

The ESP32 half of the homework; the assignment, the frames, the wiring, the board results and the notes are in the
STM32 master's README: [`01-homework-spi-request-response-stm32`](../01-homework-spi-request-response-stm32/README.md).
Started from the lecture's ESP32 master ([`00-lecture-spi-link-esp32`](../00-lecture-spi-link-esp32/)), rewritten as
a slave.

## What it does

[`src/main.c`](src/main.c), ESP-IDF through PlatformIO (`framework = espidf`):
- `init_spi()`: `spi_slave_initialize` on SPI2 with the lecture's pins (SCLK 12, MOSI 11, MISO 13, CS 10), mode 0,
  no DMA (a transfer without DMA holds up to 64 bytes; ours are 6).
- The loop: `spi_slave_transmit(..., portMAX_DELAY)` waits until the STM32 clocks a 6-byte transfer; `tx` goes out on
  MISO while MOSI fills `rx`.
  - A frame starting with `A5` is a request: the reply `5A <its seq> 11 22 33 A5` goes into `tx` for the master's
    next transfer, and one log line shows both.
  - Any other frame is the master's dummy transfer that just took the reply: `tx` goes back to zeros.

```
I (1000) SPI_SLAVE: request A5 00 01 02 03 5A -> reply 5A 00 11 22 33 A5
```

## Working with the step

`pio run -d <this folder> -t upload`, then the monitor at 115200 (the log also comes out on the native USB port).
Flash it before the STM32 master: the lecture's ESP32 firmware is a master too, and two masters drive the same wires
against each other.

## Notes

- The slave answers only if its transfer is queued before the master clocks: the STM32 waits 10 ms between the
  request and the dummy transfer. A slower log line here would eat that budget.
- While the STM32 is in reset, CS floats and a bogus transfer may show up in the log (the ESP-IDF example enables
  pull-ups on MOSI, SCLK and CS).
