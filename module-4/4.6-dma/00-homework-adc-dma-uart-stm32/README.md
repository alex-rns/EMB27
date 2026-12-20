# 00 — Homework: ADC over DMA, values to the console over UART with DMA

[← Lesson 4.6](../)

The ADC measures PA1 non-stop and the DMA puts every result into a 64-sample buffer, round and round. Twice a second
a line goes to the console: the latest sample and the oscilloscope's Vmin, Vmax, Vpp and Vavg of the 64 samples. A
second DMA stream sends the line's bytes to USART1. The CPU only starts the transfers and does the arithmetic.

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
| Values to the console over UART with DMA | `.ioc`: USART1 TX on DMA2 Stream 7, normal mode. [`app.c`](Core/Src/app.c) `app_loop()`: every 500 ms `snprintf()` of `s_adc_buf[0]` (`raw=`) into `s_tx_buf`, then `HAL_UART_Transmit_DMA()` |
| Optional oscilloscope: Vmin, Vmax, Vpp, Vavg | [`app.c`](Core/Src/app.c) `scope_measure()`: the lowest, highest and average of the 64 samples; `raw_to_mv()`: raw × 3300 / 4095; `app_loop()` prints them in mV in the same line, Vpp = Vmax - Vmin |

The lesson's code isn't in the repo: the project follows the lesson text (CubeMX ADC + DMA, `HAL_ADC_Start_DMA()`,
`HAL_UART_Transmit_DMA()`).

## How it works

| | From | To | DMA mode | Who starts it |
|---|---|---|---|---|
| ADC → memory | ADC1 data register | `s_adc_buf[0..63]` | circular: after `[63]` back to `[0]` | `app_init()`, once |
| memory → UART | `s_tx_buf` (e.g. `"raw=1035 Vmin=790 ... mV\r\n"`) | USART1 data register | normal: stops after the last byte | `app_loop()`, every 500 ms |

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
Different numbers with no code touching the buffer: the DMA keeps writing it. Before the oscilloscope the console
(`/dev/cu.usbserial-*`, 115200) gave six lines in 3.2 s, two a second; the final code keeps the 500 ms period. The
final output in CubeIDE's Console:
```
raw=1049 Vmin=788 Vmax=859 Vpp=71 Vavg=824 mV
raw=1018 Vmin=788 Vmax=859 Vpp=70 Vavg=830 mV
raw=1003 Vmin=787 Vmax=856 Vpp=69 Vavg=826 mV
```

![CubeIDE's Console showing the raw sample and Vmin, Vmax, Vpp, Vavg, one line every 500 ms](serial-console.png)

The floating PA1 sits at about 0.83 V with about 70 mV of noise.

The project builds without warnings.

## Working with the step

STM32CubeIDE: File → Open Projects from File System → this folder; Run. Open a serial monitor at 115200 on the
adapter's port; in CubeIDE: Console → Open Console ▾ → Command Shell Console → Connection Type Serial Port → New
(`/dev/cu.usbserial-*`, 115200 8N1). Watch `s_adc_buf` in the debugger (Live Expressions) to see the DMA fill it.

## Notes

- **The buffer must stay put until the DMA has sent it.** `HAL_UART_Transmit_DMA()` returns at once and the DMA reads
  `s_tx_buf` afterwards, so it is `static`: a local array would be gone, and its stack space reused, before the bytes
  leave. A second call while a transfer is running returns `HAL_BUSY` and the text is dropped (not checked here):
  the ~50-byte line takes about 4.3 ms at 115200, the period is 500 ms. Hence one line per print, not two calls.
- **PA1 floats,** so the values are noise around 1000 of 4095. A potentiometer or a wire to GND / 3V3 gives real
  readings. Only 3V3: in analog mode the pin is not 5 V tolerant (datasheet: "FT = 5 V tolerant except when in analog
  mode").
- **The oscilloscope sees only the last ~1.25 ms:** 64 samples out of the ~25,000 taken between two prints (`raw=`
  is one of them). A signal slower than that, say 50 Hz hum (a 20 ms period), shows only part of its Vpp: a bigger
  buffer or a longer sampling time widens the window.
- **The DMA keeps writing while `scope_measure()` reads,** so a few samples are newer than the rest: fine for min, max
  and average. Processing each half of the buffer in the half/complete callbacks (the lesson's way) avoids it.
- **3300 mV is assumed:** the ADC's full scale is VDDA, taken as the board's 3.3 V and not measured. A different VDDA
  scales every mV figure.
- **The ADC's DMA interrupts run although nothing uses them:** `HAL_ADC_Start_DMA()` turns on the half- and
  full-buffer interrupts, about 1,600 a second here (the 64 places wrap every ~1.25 ms). HAL's empty callbacks run;
  a bigger buffer makes them rarer.
- **The `.ioc` also holds an unused memory-to-memory DMA request** on DMA2 Stream 0, left from the setup; the code
  never starts it.
