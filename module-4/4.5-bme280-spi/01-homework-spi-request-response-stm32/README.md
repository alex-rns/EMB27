# 01 — Homework: SPI request/response, STM32 master (software CS) ↔ ESP32 slave

[← Lesson 4.5](../)

Two boards, two projects: this folder is the **STM32 master**, [`01-homework-spi-request-response-esp32`](../01-homework-spi-request-response-esp32/)
is the **ESP32 slave**. The lecture had the roles the other way round
([`00-lecture-spi-link-*`](../)). Once a second the STM32 sends a request and, 10 ms later, clocks the slave's reply out
with dummy bytes.

## Assignment

The teacher's extra homework for lesson 4.5 (translated):

> - Set up the STM32 as an SPI master with a software chip select.
> - Use the ESP32 as the slave.
> - Organise a full-duplex transfer and a request/response with dummy data.

| Point | Where |
|---|---|
| STM32 SPI master, software chip select | `.ioc`: SPI1 Full-Duplex Master, NSS Software, PA4 `SPI_CS` push-pull output starting high. [`spi_link.c`](Core/Src/spi_link.c) `spi_link_transfer()`: CS low → `HAL_SPI_TransmitReceive` → CS high |
| ESP32 as the slave | [ESP32 `main.c`](../01-homework-spi-request-response-esp32/src/main.c) `init_spi()`: `spi_slave_initialize` on SPI2, CS on GPIO10 |
| Full-duplex transfer | every `HAL_SPI_TransmitReceive` / `spi_slave_transmit`: one byte goes out on MOSI while one comes in on MISO, 8 clocks each |
| Request/response with dummy data | [`app.c`](Core/Src/app.c) `app_loop()`: the request `A5 seq 01 02 03 5A`, `HAL_Delay(10)`, then six `00` bytes that only clock the reply out into `s_rx`. The slave answers a request on the master's next transfer: `5A seq 11 22 33 A5` |

## How it works

| | STM32 (master) sends | ESP32 (slave) sends at the same time |
|---|---|---|
| Transfer 1, the request | `A5 seq 01 02 03 5A` | `00 00 00 00 00 00`: it hasn't seen the request yet |
| 10 ms | `HAL_Delay`: the slave builds the reply and queues it | logs the request, puts the reply into its tx buffer |
| Transfer 2, the reply | `00 00 00 00 00 00` (dummy) | `5A seq 11 22 33 A5`: the request's seq + dummy data |

The slave can't answer inside the request's own transfer: its bytes leave while the request's bytes are still
arriving. Hence the second transfer. The ESP32 tells a request from the dummy transfer by the first byte (`A5`) and
sends zeros after the reply, so a reset of either board puts it back in step on the next request.

Code layout: `main.c` only calls `app_init(&hspi1)` and `app_loop()`; [`app.c`](Core/Src/app.c) holds the 1 s slot
(`HAL_GetTick()`), the frames and `s_rx`; [`spi_link.c`](Core/Src/spi_link.c) owns the CS pin and the SPI handle.

## Settings and wiring

SPI mode 0 (CPOL 0, CPHA 1st edge), 8 bits, MSB first, 8 Mbit/s: SPI1 sits on APB2 at 16 MHz (HSI, no PLL),
prescaler 2. The ESP32-S3's SPI slave works up to 60 MHz (ESP-IDF SPI Slave Driver, "SCLK Frequency Requirements").

| STM32 | ESP32-S3 | Line |
|---|---|---|
| PA4 (GPIO output) | GPIO10 | CS, active low |
| PA5 | GPIO12 | SCLK |
| PA7 | GPIO11 | MOSI |
| PA6 | GPIO13 | MISO |
| GND | GND | |

Both boards run at 3.3 V logic: the wires connect directly.

## Checked on the boards

ESP32 log (the slave prints every request and its reply):
```
I (1000) SPI_SLAVE: request A5 00 01 02 03 5A -> reply 5A 00 11 22 33 A5
I (2020) SPI_SLAVE: request A5 01 01 02 03 5A -> reply 5A 01 11 22 33 A5
I (3040) SPI_SLAVE: request A5 02 01 02 03 5A -> reply 5A 02 11 22 33 A5
```
STM32 memory read over the ST-Link (`s_seq` at 0x2000002C, `s_rx` from 0x20000030, little-endian words), twice:
```
0x2000002C : 00000009 2211085A 0000A533   -> s_seq = 09, s_rx = 5A 08 11 22 33 A5
0x2000002C : 0000000A 2211095A 0000A533   -> s_seq = 0A, s_rx = 5A 09 11 22 33 A5
```
The reply carries the seq of the request it answers (`s_seq` is incremented after the exchange). Before the
request/response step, with a single transfer, the same transfer carried `A5 00 01 02 03 5A` to the ESP32 and
`5A 11 22 33 44 A5` to the STM32: the full-duplex part on its own. Both projects build without warnings.

## Working with the step

STM32: STM32CubeIDE, File → Open Projects from File System → this folder; Run. Watch `s_rx` and `s_seq` in the
debugger (Live Expressions): this side has no log output. ESP32: `pio run -d ../01-homework-spi-request-response-esp32 -t upload`,
then the monitor at 115200. Flash the ESP32 first (see the notes).

## Notes

- **Two masters fight.** The lecture's ESP32 firmware is a master that drives SCLK, MOSI and CS; the STM32 master drives
  the same wires. Flash the ESP32 slave before the STM32 master, or one output pulls high while the other pulls low.
- **SCK floats until the first transfer.** HAL enables SPI1 only inside the first `HAL_SPI_TransmitReceive`, after CS
  has gone low; until then PA5 isn't driven. RM0383 (p. 563) wants SCK pulled to its idle level (down for CPOL 0),
  otherwise the slave may see a stray edge and the first frame after a reset can shift by a bit. Not seen on the
  boards (the first frame arrived intact); a pull-down on PA5 in CubeMX would close it.
- **CS floats while the STM32 is in reset or being flashed:** the ESP32 may log a bogus transfer. ESP-IDF's
  `spi_slave` example enables pull-ups on MOSI, SCLK and CS for this.
- **The 10 ms are the slave's budget** to log the request and queue the reply. If that took longer, the dummy transfer
  would bring zeros back. `HAL_Delay` blocks the STM32's loop for those 10 ms once a second.
- **8 MHz is too fast for the kit's logic analyzer** (24 MS/s: 3 samples per clock, unreliable decoding). Raise the
  prescaler (8 → 1 MHz) to look at the frames.
- A failed `HAL_SPI_TransmitReceive` is not checked: `s_rx` then keeps the previous reply.
- **PA4 is also the chip select of the board's SPI flash** (U3 on this WeAct V3.1, wired to PA4–PA7), so every frame
  selects it too. Our frames start with `A5` or `00`, which a W25Q-family flash doesn't recognise (the chip's type is
  unverified), so it stays off MISO. A frame starting with a flash command (`03` read, `9F` ID, `05` status) would
  make it drive MISO against the ESP32. Moving CS to a free pin takes only the pin in CubeMX and one wire: the code
  uses `SPI_CS_Pin`.
