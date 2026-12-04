# 00 — Homework: a code safe on a rotary encoder

[← Lesson 3.7](../)

The lesson 3.7 homework, the safe task: a 4-digit code is entered with a KY-040 rotary encoder and logged on the
console, where each digit changes in place with `\b`. A change of direction confirms a digit, the encoder's button
resets the entry, and three failed attempts lock the safe until a restart. The right code turns an SG90 servo, the
lock. As an extra beyond the assignment, an RGB LED shows the result: green when open, red and blue blinking after a
wrong code, and without end once the safe is locked. ESP-IDF in C (PlatformIO, ESP-IDF 6.1); the git history of this
folder builds it one change per commit.

```
KY-040 CLK/DT ─► GPIO 4/5 ─► PCNT (encoder.c) ─► clicks ─┐
KY-040 SW ─────► GPIO 6 ───► button.c ─► a press ────────┤  app_main, every 20 ms: one safe_tick(+1/-1) per click,
                                                          │  safe_reset() on a press, then safe_take_event()
                                                          ▼
                                     safe.c: digits, check, attempts, state ─► console: "Code: 4271  OPEN"
                                                          │ events
                    OPENED ─► servo.c: GPIO 18 to 90° + rgb_led.c: green
                    WRONG ──► rgb_led.c: red/blue for 3 s
                    LOCKED ─► rgb_led.c: red/blue until a restart
```

## Assignment

Code and the result on GitHub. The repository name (or the branch, or a commit message) must contain the module and
lesson numbers. The link to the repository goes to the LMS.

The lesson's homework lists a refactor of the class mini project's code (an LDR turning a servo) and three encoder
tasks: servo control, a safe and a calculator. This folder does the safe:

**Task: the safe.** Use the encoder to enter a PIN code for a "safe".

1. Turning the shaft in one direction increments one digit of the code from 0 to 9.
2. The code has at most 8 digits (a hundred million combinations). Fewer is better.
3. An overflow is either an attempt or a cyclic change of the digit: your choice.
4. A change of the turning direction confirms the previous digit and starts incrementing the next one.
5. The first tick in the opposite direction confirms the previous digit, and the current one equals 0.
6. Pressing the encoder's button resets the code entered and starts a new attempt.
7. Log the code entry in the console. Use `\b` for better formatting of a digit's change in the console.
8. Limit the attempts to 3; a RESET is an attempt. When the attempts are used up, play an alarm melody and/or block
   the microcontroller until a restart.
9. A correct code plays a melody and/or turns the servo (the lock) to a set angle and/or switches a relay (gives
   access to equipment).

## How each point is done

| Point | Where | How |
|---|---|---|
| 1. One direction increments a digit | `safe.c`, `safe_tick()` | each click in the digit's direction adds 1. Both directions count up: the direction only separates the digits |
| 2. At most 8 digits | `safe.c`, `CODE_LEN` | 4 digits, 10 000 combinations; the secret code is the constant `SECRET_CODE` = 4271 |
| 3. Overflow | `safe.c`, `safe_tick()` | cyclic: `(digit + 1) % 10`, so 9 wraps to 0 |
| 4, 5. A change of direction | `safe.c`, `safe_tick()` | the first click in the other direction leaves the digit as it is and starts the next one at 0. The first digit follows the same rule: its first click, in either direction, gives 0 |
| When the code is checked | `safe.c`, `safe_tick()` | the first click back after the 4th digit confirms it; `memcmp()` compares the digits with `SECRET_CODE` |
| 6. The button resets | `button.c`, `safe.c`, `safe_reset()` | SW on GPIO 6 with the internal pull-up, read every 20 ms; a press drops the digits and starts a new entry |
| 7. The console log with `\b` | `safe.c` | `Code: ` then the digits; a digit that changes is overwritten in place with `\b`; `fflush(stdout)` after every print without `\n` |
| 8. 3 attempts, RESET is one | `safe.c`, `use_attempt()` | WRONG and RESET each use one and print `(attempt N of 3)`; after the third the safe is locked: it ignores the encoder and the button until a restart. No melody |
| 9. A correct code turns the servo | `safe.c` → `main.c` → `servo.c` | the safe stays open until a restart and reports the event `SAFE_EVENT_OPENED`; `main.c` turns the servo from 0° (closed) to 90° (open). No melody or relay |
| Extra: an RGB LED shows the result | `rgb_led.c`, `main.c` | green when open; red and blue in turn (250 ms each) for 3 s after a wrong code; the same without end when locked. The blinking runs from `rgb_led_update()` every loop and the time from `esp_timer_get_time()`, so the encoder and the button keep working while it blinks |

`main.c` is only glue: it feeds the encoder's clicks and the button into the safe and turns the safe's events into the
servo and the LED. The safe knows no pins, and the drivers know nothing about the safe.

## Wiring

| Part | ESP32-S3 |
|---|---|
| KY-040 `CLK` (A) | GPIO 4 |
| KY-040 `DT` (B) | GPIO 5 |
| KY-040 `SW` (the push button) | GPIO 6 (internal pull-up) |
| KY-040 `+`, `GND` | `3V3`, `GND` |
| SG90 servo: yellow (signal) | GPIO 18 |
| SG90 servo: red, brown | +5 V and GND of the breadboard power module (MB-102); its GND joined to the board's `GND` |
| RGB LED (common cathode): R, G, B | GPIO 15, 16, 17, straight to the pins |
| RGB LED: the common leg | one resistor (100–220 Ω) to `GND` |
| USB | the board's UART port (the CH343P bridge), 115 200 baud |

## Checked on the board

Each commit up to the READMEs was flashed and checked with PlatformIO's serial monitor. The review fixes after them
were built, and the firmware with them was checked once:

| Commit | What was done | What was seen |
|---|---|---|
| The encoder from lesson 3.6 | turned back and forth | `clicks 1, 0, -1, 0, 1, 2, 3` with the right directions, as in 3.6 |
| Digit entry | 3 clicks clockwise, 1 back, 11 more back | `Code: 2`, then `20`, then `21`: the digit changed in place, 9 wrapped to 0 |
| 4-digit code | 4271, then a wrong code | `4271  OPEN`; `0110  WRONG`; a new `Code: ` after each |
| The button | a reset after some digits; then 3 presses without turning | `00  RESET`, `Code: 041  RESET`; three lines `Code:   RESET`, one per press, no stray digits |
| 3 attempts | three wrong codes | `WRONG (attempt 1 of 3)` … `(attempt 3 of 3)`, then `No attempts left: locked until a restart` |
| The servo lock | 4271; then turning and pressing; then RST | `OPEN` and the servo at 90°; no reaction while open; after RST the servo back at 0° and a new `Code: ` |
| Extra: green LED | 4271 | green with `OPEN` |
| Extra: 3 s alarm | a wrong code, turning during the blinking, then 4271 | red and blue for 3 s, then dark; the digits kept appearing while it blinked; green with `OPEN` |
| Extra: endless alarm | three wrong codes, then RST | after the third the LED blinked without end; RST turned it off |
| After the review fixes | three button presses, after a few digits or none; RST, then three more | `Code: 0  RESET (attempt 1 of 3)`, `Code: 042  RESET (attempt 2 of 3)`, `Code:   RESET (attempt 3 of 3)`, then `No attempts left: locked until a restart`; after RST the same with `03` and `00` |

Not checked on the board, built only: a button held during a restart (the review fix reads its level at init, so it
is not a press), the LED colours after the review made them a plain enum, and the last change, the loop of `main.c`
split into three functions (the code only moved).

## Notes

- **`\b` needs a real terminal.** It moves the cursor one character back, and the next character overwrites the old
  one. PlatformIO's monitor passes it through, and VS Code's terminal executes it. A web console shows it as a box,
  and Hercules (a serial terminal for Windows) just appends the new text.
- **Text without `\n` waits in a buffer.** ESP-IDF's `stdout` sends a line when it ends, so every print that ends
  without `\n` is followed by `fflush(stdout)`, or the digit would appear only after the next line.
- **The first `Code: ` can be missing in the monitor.** After an upload PlatformIO reopens the monitor once the board
  has already printed it. Press RST with the monitor open to see the output from the start.
- **The encoder is read every 20 ms.** The PCNT keeps counting in hardware between reads, and `main.c` calls
  `safe_tick()` once per click, so no click is lost. But a click and a click back between two reads cancel out to 0,
  and the change of direction would be lost: 20 ms is shorter than a hand can do that.
- **The slow polling is the button's debounce.** The contacts bounce for a few ms, less than the 20 ms between two
  reads, so one press is seen once. `button_pressed()` reports only the change from up to down, not the holding.
- **The KY-040's button can disturb an encoder line.** A logic analyzer check during lesson 3.6 caught one encoder
  line dropping for a moment in 5 of 8 presses. If that showed up here, a press could add a stray digit after `RESET`;
  it did not happen in this run.
- **Locked and open are states, not a halt.** The chip keeps running and the loop keeps reading the encoder; the safe
  only ignores the input. RST restarts the program, and the `static` variables start from their initial values again.
- **One resistor for the RGB LED.** It sits on the common cathode, so it limits every colour, but only while one
  colour lights at a time: two at once would share it, and the one with the lower forward voltage (red) would take
  most of the current. The code can't light two at once: `rgb_color_t` names one colour, and each pin is on only
  when the colour is its own.
- **The servo needs its own 5 V** (about 100–250 mA while moving) and a joined ground. The board's 5V pin is not fed
  from USB on this board.
- **The secret code sits in the firmware as plain digits.** Anyone who reads the flash can find it. A real lock
  would store a hash of the code instead.

## Working with the step

- **Build / Upload:** `pio run -d 00-homework-safe-esp32` (add `-t upload`), or the PlatformIO buttons with this
  folder in the VS Code workspace.
- **Serial Monitor:** the UART USB-C port, 115 200 baud (set in `platformio.ini`).
