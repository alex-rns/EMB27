# 00 — Homework: an I²C clock on the STM32 (Black Pill)

[← Lesson 4.3](../)

The lesson 4.3 homework (registers and libraries for I²C sensors): an SSD1306 OLED shows the time and the date read
from a DS1307 real-time clock, a seconds bar, and the temperature, humidity and pressure from a BME280, all three
chips on one I²C bus. Built on the WeAct Black Pill (STM32F411CEU6) in C, a superloop. The starting point is the
lecture project (`module-4/4.2-i2c/00-lecture-i2c-stm32`: the scanner, the OLED and RTC libraries, a loop drawing
HH:MM:SS), copied here in its own pull request (#54), so this folder's history shows only the homework's changes,
one change per commit. CubeMX's `main.c` only calls `app_init()` and `app_loop()`; the code lives in four modules:
`app` (the glue), `rtc_clock` (the DS1307), `weather_sensor` (the BME280) and `clock_display` (the OLED), each over a
library from GitHub.

## Assignment

Lesson 4.3 homework: an I²C clock.

The code and the result go to GitHub. The repository name (or the branch, or a commit message) must contain the module
number and the lesson number. The link to the repository goes into the LMS.

Task:

- Initialize the SSD1306 display (128×64) and make it work correctly.
- Read the current time from the DS1307.
- Show the time as HH:MM:SS (15:33:59).
- Show the date as EEE DD.MM.YYYY (Sat 14.02.2026).
- Update the screen at least once a second.
- The code must be structured (separate functions for the initialization, reading the time and updating the display).

Optional:

- Connect a DS18B20. Show the temperature under the time.
- Animate the seconds/minutes/hours (a progress bar, a spinner, dots, etc.).
- The hours and minutes in bold text, everything else in regular text. You can copy the style of a Casio-type watch.

## How each point is done

| Point | Where | How |
|---|---|---|
| The SSD1306 works | `clock_display.c` | `ssd1306_Init()` (afiskon/stm32-ssd1306; `ssd1306_conf.h`: STM32F4, I2C1, address 0x3C). Every frame is drawn into the library's 1 KB RAM buffer and sent with one `ssd1306_UpdateScreen()` |
| The time from the DS1307 | `rtc_clock.c` | eepj/stm32-ds1307: `DS1307_Init()` clears the clock-halt bit, `rtc_clock_read()` fills a `clock_time_t` with the time and the date. The clock was set once with `rtc_clock_set()` (`RTC_SET_ON_BOOT` in `app.c`) |
| HH:MM:SS | `clock_display.c` | `%02d:%02d` in `Font_16x26`, the seconds `%02d` in `Font_11x18` next to them |
| EEE DD.MM.YYYY | `clock_display.c` | `%s %02d.%02d.%04d` in `Font_7x10`; the day name from `DOW_NAMES[dow - 1]` (1 = Monday) |
| At least once a second | `app.c` | read, draw (~100 ms: the whole screen at 100 kHz), `HAL_Delay(100)`: a new frame every ~200 ms. The lecture's `HAL_Delay(1000)` made one pass 1137.5 ms long (measured with a logic analyzer), so the screen skipped a second every 7-8 s |
| Structured code | `app.c`, `rtc_clock.c`, `weather_sensor.c`, `clock_display.c` | initialization: `app_init()` → `clock_display_init()`, `rtc_clock_init()`, `weather_sensor_init()`; reading the time: `rtc_clock_read()`; updating the display: `clock_display_show()` |
| Optional: the temperature under the time | `weather_sensor.c`, `clock_display.c` | from the BME280 that already sits on the bus (0x76) instead of a DS18B20: no new wiring or pin, and it stays I²C, the lesson's topic. Bosch's library, shown in 0.1 °C |
| Optional: an animation | `clock_display.c` | a seconds bar along the bottom 6 rows: `sec × 128 / 60` px wide, 1 px at :00, 126 px at :59 |
| Optional: bold HH:MM, Casio style | `clock_display.c` | HH:MM in the big `Font_16x26`, the seconds in `Font_11x18` next to them with the digit bottoms on one line, everything else in `Font_7x10` |
| Extra: humidity and pressure | `weather_sensor.c` | the same BME280 read gives them; whole %RH and hPa |
| Module and lesson in the name | git | the folder `module-4/4.3-i2c-registers/`, the branch `module-4/4.3-i2c-registers-homework`, every commit message starts with `module-4/4.3-i2c-registers:` |

## The screen

```
 ┌──────────────────────────────┐
 │    13:05 42                  │  rows  2-27: HH:MM in Font_16x26, SS in Font_11x18
 │                              │
 │ Sat 12.12.2026               │  rows 31-40: Font_7x10, centred
 │ 23.4C 45% 1013hPa            │  rows 44-53: Font_7x10, centred
 │ ████████████████             │  rows 58-63: the seconds bar
 └──────────────────────────────┘
```

The big font's digits fill rows 0-20 of its 26-row cell and the small font's rows 1-14 of 18 (counted in
`ssd1306_fonts.c`), so the seconds start 6 rows lower than HH:MM to put both on one baseline.

## Architecture

```
 ┌─────────────────────────────────────────────────────────────────────┐
 │ main.c (CubeMX): the inits, app_init(&hi2c1), app_loop() in while(1)│
 └─────────────────────────────────┬───────────────────────────────────┘
                                   │
 ┌─────────────────────────────────▼───────────────────────────────────┐
 │ app.c: init order; each pass: read the time, read the weather,      │
 │ draw both, wait 100 ms                                              │
 └──────────┬───────────────────────┬───────────────────────┬──────────┘
            │                       │                       │
 ┌──────────▼─────────┐  ┌──────────▼─────────┐  ┌──────────▼──────────┐
 │ rtc_clock          │  │ weather_sensor     │  │ clock_display       │
 │ • clock_time_t     │  │ • weather_t        │  │ • the layout        │
 │ • DS1307, 0x68     │  │ • BME280, 0x76     │  │ • SSD1306, 0x3C     │
 │ • eepj/stm32-ds1307│  │ • Bosch's API      │  │ • afiskon/ssd1306   │
 └────────────────────┘  └────────────────────┘  └─────────────────────┘
```

Each module wraps one chip's library; `app.c` is the only code that connects them, and `main.c` includes only
`app.h`. `clock_display` takes plain values (`clock_time_t`, `weather_t`) and knows nothing about the chips that
measured them.

## The libraries

| Library | Folder | Version | License | Changed |
|---|---|---|---|---|
| [afiskon/stm32-ssd1306](https://github.com/afiskon/stm32-ssd1306) | `Core/Src/ssd1306` | 25bd2e9 | MIT | `ssd1306_conf.h` made from the template for the F4 and I2C1; the lecture's `ssd_1306_GetGarfield()` in `ssd1306_tests` (not used here) |
| [eepj/stm32-ds1307](https://github.com/eepj/stm32-ds1307) | `Core/Src/ds1307` | 9ff9b0f | MIT | renamed to `ds1307.c/.h`, so the `.c` includes `ds1307.h` |
| [boschsensortec/BME280_SensorAPI](https://github.com/boschsensortec/BME280_SensorAPI) | `Core/Src/bme280` | c90d419 | BSD-3-Clause | nothing (the repository's `.gitattributes` stores it with LF instead of CRLF) |

**How Bosch's library is connected.** The library doesn't touch any bus itself (the BME280 talks I²C or SPI), so
`weather_sensor.c` gives it three small functions: read and write registers with `HAL_I2C_Mem_Read` /
`HAL_I2C_Mem_Write` at address 0x76, and wait with `HAL_Delay`. At start `bme280_init()` checks the chip id (0x60),
resets the chip and reads its factory calibration; then the settings (one sample per value, no filter) and normal
mode, in which the sensor measures on its own; then a 10 ms wait for the first result (one measurement takes at
most 9.3 ms, datasheet p. 51). In the loop `bme280_get_sensor_data()` returns the compensated temperature, humidity
and pressure. Of the whole API, those four calls are all this project uses; Bosch's own example is longer because it runs on their COINES USB board
and prints every error code.

**Why this one.** The BME280's raw readings need its calibration and Bosch's compensation formulas, and the course
page says to take a library for that. Bosch's is the maker's own, builds with `-Wall -Wextra` without a warning and
needs no change. Two simpler STM32 HAL libraries were looked at: ciastkolog/BMP280_STM32 has no license (it can't be
copied into a public repository), and Afebia/BME280-STM32-V2 (MIT) doesn't build at its last commit (its header
ends with `#endif` without an `#if` and lacks its includes) and loops forever in `Reset_BME280()` when the chip id
is not 0x60. Its default build computes in `double`, which the F411's FPU doesn't do in hardware: about 6 KB of
software floating point in flash. The integer build needs a define for the whole project, which would mean editing
the library or the build settings.

## Project

| Pin | CubeMX setting | Used for |
|---|---|---|
| PB6 | I2C1_SCL | the bus clock |
| PB7 | I2C1_SDA | the bus data |
| PA9 / PA10 | USART1 TX / RX, 115200 | from the lecture's scanner; not used by the homework |
| PA13 / PA14 | SYS: Serial Wire | SWDIO / SWCLK for the ST-Link |

**Clock:** HSI 16 MHz, no PLL (the lecture's settings). **I2C1:** standard mode, 100 kHz.
STM32Cube FW_F4 V1.28.3, CubeMX 6.18.1, CubeIDE 2.2.0.

## Wiring

| Address | Chip | Module |
|---|---|---|
| 0x3C | SSD1306 | 0.96" OLED, 128×64 |
| 0x68 | DS1307 | the RTC module, with its backup battery |
| 0x50 | an EEPROM | answers the scan; not used |
| 0x76 | BME280 | a module silkscreened "BME/BMP280": the chip id 0x60 says BME280 |

Every module's SDA goes to PB7 and SCL to PB6; VCC and GND from the board, one common ground. The I2C scanner of the
lecture found these four addresses on this bus.

## Notes

- **One frame takes ~100 ms of the bus.** `ssd1306_UpdateScreen()` sends 8 pages of 128 bytes plus 3 commands each:
  12 ms per page at 100 kHz, measured with a logic analyzer in the lecture. The SSD1306 allows 400 kHz, which would
  make it four times shorter; the speed is a CubeMX setting.
- **The DS1307 is read in seven separate transfers** (the library has no burst read). If the second ticks between
  them, one frame can show fields from two moments: 12:59:00 instead of 13:00:00, or yesterday's date at midnight,
  for ~200 ms. One read of registers 0x00-0x06 would fix it.
- **A chip that drops off the bus is not handled** (the assignment doesn't ask for it): eepj's DS1307 library ignores
  HAL's results, and `weather_sensor.c` doesn't check the Bosch calls either, so the screen shows wrong numbers, not
  an error. A garbage day number would also make `DOW_NAMES[t->dow - 1]` read outside the table.
- **24-hour mode only:** the library's `GetHour()` masks the 12/24 h bits away, and `rtc_clock_set()` writes 24 h.
- **The day of the week is ours:** the DS1307 only increments it at midnight, 1 = Monday is this code's choice.
- **The year needs `rtc_clock_set()` once:** the chip keeps two digits, the library stores the century in the
  DS1307's RAM (register 0x10) in `SetYear()` and reads it back in `GetYear()`. RAM never written gives a wrong year.
- **Setting the clock:** set `RTC_SET_ON_BOOT` to 1 and `RTC_SET_TIME` a little ahead, flash, then set it back to 0
  and flash again. Left at 1, every reset would rewind the clock. This one was set to 2026-12-12 12:58:00 by the
  Mac's clock.
- **Accuracy decides the steps** (BME280 datasheet BST-BME280-DS001 rev 1.23): temperature ±0.5 °C (p. 12), humidity
  ±3 %RH (p. 9), pressure ±1 hPa (p. 11). The tenth of a degree is resolution, not accuracy. The values are cut,
  not rounded, and the temperature's text assumes it is above 0 °C (below it, -0.5 °C would print as `0.-5C`).
- **The pressure is absolute**, at the sensor's height. Weather reports reduce it to sea level, about 1 hPa more per
  8 m of height.
- **Every frame starts from a black buffer** (`ssd1306_Fill(Black)`): the library only sets pixels, so without it a
  shorter text or bar would leave the end of the longer one on the screen.
- **The text buffer has room to spare** (`TEXT_SIZE` 32, the longest real text is 17 characters): GCC's
  `-Wformat-truncation` counts each number at its type's widest (a `uint8_t` as 3 digits). The lecture's
  `char s_time[9]` warned for that reason.
- **The OLED library takes `hi2c1` by itself** (`SSD1306_I2C_PORT` in `ssd1306_conf.h`); the DS1307 and the BME280
  get the handle from `app_init()`.

## Checked on the board

| Check | Result |
|---|---|
| The build | `.github/scripts/build-stm32.sh`'s flags (CubeIDE's GCC 14.3, `-Wall -Wextra`): 0 warnings at every commit; the library commit builds on its own. cppcheck on our modules: only "never used" for `app_init`/`app_loop` (called from `main.c`, outside the check) and `rtc_clock_set` (its call sits under `#if RTC_SET_ON_BOOT`) |
| Seconds | one by one on the screen, none skipped (watched by the author); the lecture's loop skipped one every 7-8 s |
| Setting the clock | the set build was timed by the Mac's clock to write 12:58:00 (its flash finished at 12:57:59), the normal build followed at 12:58:01; the author then approved the time on the screen |
| The date | `Sat 12.12.2026` on Saturday, 2026-12-12 |
| The BME280 | read from RAM over the ST-Link while 5a4e3db ran: chip id 0x60, calibration dig_T1 / dig_T2 / dig_T3 = 28487 / 26146 / 50, the same values a direct register read gave before the library replaced it |
| The weather line | room values on the screen, judged plausible by the author (the numbers were not written down) |
| 66be993 (simplify) | the flash image byte for byte the same before and after it |

## Working with the step

- **Open:** in CubeIDE, File → Open Projects from File System → this folder (opened in place, not copied into the
  workspace).
- **Build:** Project → Build Project (the hammer). After a pull that adds `.c` files, refresh the project (F5) first:
  CubeIDE writes its `Debug/` makefiles from the files it has seen.
- **Flash:** Run → Run As → STM32 C/C++ Application, with the ST-Link connected. Launch files (`*.launch`) hold
  absolute paths and are not committed, so the first Run creates one.
- **Change pins or peripherals** in `00-homework-i2c-clock-stm32.ioc` with CubeMX, then regenerate: everything in
  CubeMX's files outside the `USER CODE` blocks is rewritten.
