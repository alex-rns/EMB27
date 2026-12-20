# 00 — Homework: ADC over DMA, values to the console over UART with DMA

[← Lesson 4.6](../)

The ADC measures PA1 non-stop and the DMA puts every result into a 64-sample buffer, round and round. Twice a second
one sample goes to the console as text, and a second DMA stream sends its bytes to USART1. The CPU only starts the
transfers.

## Assignment

Lesson 4.6 homework (translated):

> Code and a demo of the finished work on GitHub. The repository name (or the branch or the commit message) must
> contain the module and lesson number. A link to the repository in the LMS.
>
> Task
> - Read the ADC values using DMA (the code from the lesson).
> - Send the values read to the console over UART using DMA.
>
> Optional
> - Implement an oscilloscope function and show Vmin, Vmax, Vpp, Vavg in the console.

| Point | Where |
|---|---|
| Read the ADC with DMA | `.ioc`: ADC1 IN1 (PA1), continuous, DMA2 Stream 4 circular, half-word. [`app.c`](Core/Src/app.c) `app_init()`: one `HAL_ADC_Start_DMA()` into `s_adc_buf[64]` |
| Values to the console over UART with DMA | `.ioc`: USART1 TX on DMA2 Stream 7, normal mode. [`app.c`](Core/Src/app.c) `app_loop()`: every 500 ms `snprintf()` of `s_adc_buf[0]` into `s_tx_buf`, then `HAL_UART_Transmit_DMA()` |
| Optional oscilloscope | not done |

The lesson's code isn't in the repo: the project follows the lesson text (CubeMX ADC + DMA, `HAL_ADC_Start_DMA()`,
`HAL_UART_Transmit_DMA()`).

## How it works

| | From | To | DMA mode | Who starts it |
|---|---|---|---|---|
| ADC → memory | ADC1 data register | `s_adc_buf[0..63]` | circular: after `[63]` back to `[0]` | `app_init()`, once |
| memory → UART | `s_tx_buf` (e.g. `"1035\r\n"`) | USART1 data register | normal: stops after the last byte | `app_loop()`, every 500 ms |

`main.c` only calls `app_init(&hadc1, &huart1)` and `app_loop()`.

## Settings and wiring

HSI 16 MHz, no PLL; APB2 16 MHz, ADC clock 8 MHz (PCLK2 / 2). ADC 12-bit, 144-cycle sampling: one conversion takes
156 ADC clocks, about 51,000 samples a second. USART1 115200 8N1. NVIC: DMA2 Stream 4, DMA2 Stream 7 and USART1
(HAL ends a DMA transmit in the USART1 interrupt).

| Black Pill | Connected to |
|---|---|
| PA1 (ADC1_IN1) | nothing: the input floats |
| PA9 (USART1_TX) | RX of a USB-UART adapter (CH340) |
| GND | GND of the adapter |

PA10 (USART1_RX) is configured but not used.

## Checked on the board

The ADC buffer read over the ST-Link twice, one second apart (64 samples, two per 32-bit word, low half first):
```
0x20000028 : 0415042D 042603F7 ...   -> [0] = 1069, [1] = 1045
0x20000028 : 03F60415 0409041F ...   -> [0] = 1045, [1] = 1014
```
Different numbers with no code touching the buffer: the DMA keeps writing it. The console (`/dev/cu.usbserial-*`,
115200), 3.2 s:
```
1020
1023
1062
1014
1052
1046
```
Six lines in 3.2 s: two a second. The same stream in CubeIDE's Console:

![CubeIDE's Console showing the ADC values, one line every 500 ms](serial-console.png)

The project builds without warnings.

## Working with the step

STM32CubeIDE: File → Open Projects from File System → this folder; Run. Open a serial monitor at 115200 on the
adapter's port; in CubeIDE: Console → Open Console ▾ → Command Shell Console → Connection Type Serial Port → New
(`/dev/cu.usbserial-*`, 115200 8N1). Watch `s_adc_buf` in the debugger (Live Expressions) to see the DMA fill it.

## Notes

- **The buffer must stay put until the DMA has sent it.** `HAL_UART_Transmit_DMA()` returns at once and the DMA reads
  `s_tx_buf` afterwards, so it is `static`: a local array would be gone, and its stack space reused, before the bytes
  leave. A second call while a transfer is running returns `HAL_BUSY` and the text is dropped (not checked here):
  6 bytes take about 0.5 ms at 115200, the period is 500 ms.
- **PA1 floats,** so the values are noise around 1000 of 4095. A potentiometer or a wire to GND / 3V3 gives real
  readings. Only 3V3: in analog mode the pin is not 5 V tolerant (datasheet: "FT = 5 V tolerant except when in analog
  mode").
- **One sample of many reaches the console:** about 25,000 conversions happen between two prints; `s_adc_buf[0]` is
  just the latest value in that place.
- **The ADC's DMA interrupts run although nothing uses them:** `HAL_ADC_Start_DMA()` turns on the half- and
  full-buffer interrupts, about 1,600 a second here (the 64 places wrap every ~1.25 ms). HAL's empty callbacks run;
  a bigger buffer makes them rarer.
- **The `.ioc` also holds an unused memory-to-memory DMA request** on DMA2 Stream 0, left from the setup; the code
  never starts it.
