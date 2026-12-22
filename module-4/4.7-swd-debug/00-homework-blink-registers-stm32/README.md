# 00 — Homework: blink with a button-switched period, registers only

[← Lesson 4.7](../)

The Black Pill's LED blinks at a steady rate; the KEY button switches the period between 1000 and 200 ms. The LED, the
button and the timer are set up and used with direct register access, no HAL. Checked with the debugger over SWD.

## Assignment

The teacher's homework for lesson 4.7, "SWD debug" (translated):

> The LED turns on and off at equal intervals (blink).
>
> A button changes the blink period at will.
>
> The code runs on the STM32F411CEU6, aka Black Pill.
>
> The code uses direct register access, without HAL for the business logic (blink).
>
> *How to work with the registers is easy to find by going to the implementation of the HAL wrappers.

| Point | Where |
|---|---|
| The LED blinks at equal intervals | [`app.c`](Core/Src/app.c) `app_loop()`: when `s_period_ms` has passed on TIM2's millisecond count, `GPIOC->ODR ^= 1 << 13` |
| A button changes the period | `app_loop()`: a press of KEY (PA0 reads 0 in `GPIOA->IDR`) switches `s_period_ms` between 1000 and 200 ms; a change counts only 50 ms after the previous one (contact bounce) |
| STM32F411CEU6 Black Pill | this STM32CubeIDE project |
| Registers, no HAL in the blink logic | `app_init()`: `RCC->AHB1ENR` / `APB1ENR` (clocks), `GPIOC->MODER` (PC13 output), `GPIOA->PUPDR` (PA0 pull-up), `TIM2->PSC` / `EGR` / `CR1` (1 ms count). `main.c` only calls `app_init()` and `app_loop()` |

## Settings and wiring

CubeMX sets only the clock (HSI 16 MHz, no PLL) and the debug pins (Serial Wire, PA13 / PA14); `HAL_Init()` and the
clock setup stay in `main.c`. No pins or timers in CubeMX: the code sets them up.

Nothing to wire: the LED and the button are on the board.

| Part | Pin |
|---|---|
| LED (blue, on when the pin is LOW) | PC13 |
| KEY button (to GND) | PA0, internal pull-up |
| ST-Link V2 | SWDIO, SWCLK, GND, 3.3V |

## Checked on the board

- The LED blinks 1 s on, 1 s off; KEY switches it to 0.2 s and back; one press, one switch.
- In the debugger (CubeIDE, ST-LINK GDB server): a breakpoint on the toggle line stops the first time with `now = 1000`,
  i.e. 1000 ms after TIM2 started:

  ![CubeIDE stopped on the breakpoint at GPIOC->ODR ^= (1u << LED_PIN) in app_loop(); Variables: now = 1000, pressed = 0](debug-breakpoint.png)

- In the SFRs view, GPIOC ODR13 is 0 before the toggle line (the LED on) and 1 after one Step Over (ODR = 0x2000, the
  LED off):

  ![SFRs view before the step: GPIOC ODR = 0x0, ODR13 = 0](debug-sfr-before.png)

  ![After Step Over: GPIOC ODR = 0x2000, ODR13 = 1](debug-sfr-after.png)

## Notes

- **Clock first:** writes to a peripheral whose clock is off in `RCC` are ignored, so `app_init()` starts with the clocks.
- **`EGR = UG`:** a new `PSC` takes effect only at the next update event. Without it the first one would come when the
  32-bit counter overflows, after about 4.5 minutes at 16 MHz, and until then the count would run in 1/16 µs, not ms.
- **The period follows the clock:** `PSC = 16000 - 1` is right for 16 MHz only; another clock in CubeMX needs another `PSC`.
- **TIM2 keeps counting while the debugger halts the CPU** (by default: `DBG_TIM2_STOP` in `DBGMCU_APB1_FZ` is 0,
  RM0383 §23.16.4), so after a stop longer than the period the LED toggles at once on Resume.
