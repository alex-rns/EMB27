# 01 — Homework: a KY-040 rotary encoder on the ESP32-S3's pulse counter (PCNT)

[← Lesson 3.6](../)

The lesson 3.6 homework: a KY-040 rotary encoder counted in hardware by one PCNT unit of the ESP32-S3. Two channels
decode the A/B lines in X4 (4 counts per click), a glitch filter drops the shortest contact bounce, and the program
prints the click number and the direction whenever they change. ESP-IDF in C (PlatformIO, ESP-IDF 6.1); the git
history of this folder builds it one change per commit.

```
KY-040 CLK (A) ──► GPIO 4 ──┬──► PCNT channel A: counts A's edges, B's level gives the direction ──┐
KY-040 DT  (B) ──► GPIO 5 ──┴──► PCNT channel B: counts B's edges, A's level gives the direction ──┴──► one 16-bit counter
                                                                                                         (glitch filter 10 µs)
                                                                                                                  │ every 200 ms
                                              app_main: prints "clicks N, clockwise" on a change ◄── encoder_clicks() = count / 4
```

## Assignment

Connect an encoder to the ESP32 using the PCNT module.

## How each point is done

| Point | Where | How |
|---|---|---|
| The encoder on the ESP32 | `encoder.c`, wiring below | the KY-040's CLK and DT on GPIO 4 and 5, its own pull-ups keep both lines high between clicks |
| Counted by the PCNT module | `encoder.c`, `encoder_init()` | one PCNT unit with two channels, the setup of Espressif's `rotary_encoder` example: channel A counts A's edges with B's level as the direction, channel B the other way round, so all 4 edges of a click count (X4). The full 16-bit range (-32768..32767) |
| Contact bounce | `encoder.c`, `encoder_init()` | `pcnt_unit_set_glitch_filter()`: pulses shorter than 10 µs are ignored on both inputs (the hardware allows up to about 12.8 µs) |
| A readable result | `encoder.c`, `encoder_clicks()`; `main.c` | the count divided by 4 is the click number, positive clockwise; `app_main()` reads it every 200 ms and prints it with the direction only when it changes |

## Wiring

| KY-040 | ESP32-S3 |
|---|---|
| `CLK` (A) | GPIO 4 |
| `DT` (B) | GPIO 5 |
| `+` | `3V3` |
| `GND` | `GND` |
| `SW` (the push button) | not connected |
| USB | the board's UART port (the CH343P bridge), 115 200 baud |

## Checked on the board

The KY-040 has 20 clicks per turn, and the logic analyzer (before the homework) showed that both lines rest high
between clicks and that one click is one full A/B cycle, 4 edges. So with correct counting every count at rest is a
multiple of 4 (2 in X2), whatever the turning was. The count was printed every 200 ms while the knob was turned:

| Commit | Turning | The count at rest | What it shows |
|---|---|---|---|
| X2, one channel | back and forth, slow and fast | -5, -1, 41, 63, 75 | odd numbers: edges counted with the wrong level of the other line (bounce) |
| X4, two channels | one click, then back | -4, then 0 | 4 counts per click |
| X4, two channels | a slow turn | -4, -8, ... -24, then -30, -34, ... -82 | 4 per click, but an error of 2 crept in on the way |
| X4, two channels | fast turns | -12, 58 | not multiples of 4 |
| X4 + glitch filter | one click, then back | -4, then 0 | 4 counts per click |
| X4 + glitch filter | a slow turn, then a fast one back | 8, 12, 16, ... 32, 44, then 8 | every rest a multiple of 4 |
| click number | 3 clicks clockwise (with the sign still flipped) | clicks 14, 13, 12 | the count rises clockwise, so the click number is the count / 4 without a minus |
| click number, final | slowly clockwise, then back; fast turns | clicks 1, 2, ... 7 clockwise; 6, 5, 3, 0, -1, -6, -7 counterclockwise; 0, 7, 23 clockwise | positive clockwise; a fast turn jumps several clicks per printed line |

The serial monitor with the final code:

![The serial monitor with the final code](serial-monitor.png)

With the filter no count at rest was off by 2 in this run. Whether a fast turn can still lose whole clicks was not
checked: that needs a mark on the knob and a return to it, comparing the count before and after.

## Notes

- **Why X4 is steadier than X2.** In X4 every change of either line counts, with the other line's level as the
  direction. A bouncing contact flips one line back and forth while the other stands still: each flip counts +1 and
  then -1, and the pair cancels. In X2 the changes of B are not counted, so a bounce on B near an edge of A makes A's
  edge count with the wrong direction, and the error stays.
- **The glitch filter can't remove all bounce.** Its limit is 1023 APB cycles, about 12.8 µs; mechanical bounce can
  last up to milliseconds. The longer bounce is harmless in X4 (see above); the filter removes the shortest pulses, the
  ones that make both lines look as if they changed at the same moment.
- **No internal pull-ups.** The PCNT driver only enables the pins as inputs. The KY-040 board has its own pull-up
  resistors; a bare encoder without them would need `gpio_pullup_en()` on both pins, or the lines would float.
- **The 16-bit limit.** The count resets to 0 at -32768 or 32767, which is about 8 000 clicks (400 turns) one way.
  For a knob that is never reached; a motor's encoder would need the driver's `accum_count` flag with watch points at
  the limits.
- **Reading every 200 ms loses nothing.** The PCNT counts in hardware all the time; the loop only reads the number.
  During a fast turn one printed line can jump by several clicks.
- **A part-way click.** Integer division drops the remainder, so between two clicks (1..3 counts) the click number
  doesn't change yet; at rest it is exact.

## Working with the step

- **Build / Upload:** `pio run -d 01-homework-encoder-pcnt-esp32` (add `-t upload`), or the PlatformIO buttons with
  this folder in the VS Code workspace.
- **Serial Monitor:** the UART USB-C port, 115 200 baud (set in `platformio.ini`).
