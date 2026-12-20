# 01 — Homework (bonus): UART echo over DMA, round-trip time measured by a script

[← Lesson 4.6](../)

The board receives every packet on USART1 with DMA and sends it straight back with DMA. A Python script on the Mac,
[`rtt.py`](rtt.py), sends packets back to back, checks each echo byte for byte and measures the round-trip time (RTT).

## Assignment

The teacher's bonus homework for lesson 4.6 (translated):

> Generate a Python script that sends a continuous stream of data to the COM port, at 57600 at least, or at 115200.
> The board's task: receive it with DMA and send the echo back to the COM port with DMA.
>
> The script measures the round-trip time.
> The lowest RTT wins :)

| Point | Where |
|---|---|
| A script streaming data to the COM port at 57600 / 115200 | [`rtt.py`](rtt.py): packets back to back (the next one goes out as soon as the echo is back), 115200 by default, `-b` for another baud rate |
| The board receives with DMA | `.ioc`: USART1_RX on DMA2 Stream 2, normal mode. [`app.c`](Core/Src/app.c) `start_receive()`: `HAL_UARTEx_ReceiveToIdle_DMA()` into `s_rx_buf[64]`, the half-buffer callback off |
| The echo goes back with DMA | `.ioc`: USART1_TX on DMA2 Stream 7. [`app.c`](Core/Src/app.c) `HAL_UARTEx_RxEventCallback()`: `memcpy()` into `s_tx_buf`, `HAL_UART_Transmit_DMA()`, the receive started again |
| The script measures the RTT | [`rtt.py`](rtt.py): `time.perf_counter()` around `write()` + `read()`, min / avg / max, next to the bytes' time on the wire |

## How a packet travels

| # | What happens | Who does it |
|---|---|---|
| 1 | `rtt.py` writes a packet (32 bytes by default) and starts the clock | the Mac |
| 2 | USB → CH340 adapter → bits on PA10 | the adapter |
| 3 | each byte from USART1's data register → `s_rx_buf` | **DMA2 Stream 2** |
| 4 | the line stays quiet for one character time: IDLE; HAL stops the DMA and calls `HAL_UARTEx_RxEventCallback(huart, size)` | USART1 interrupt + HAL |
| 5 | `s_rx_buf` → `s_tx_buf` (`memcpy`), the transmit started, the receive started again | **the CPU**, inside the interrupt |
| 6 | the bytes of `s_tx_buf` → USART1's data register → bits on PA9 | **DMA2 Stream 7** + USART1 |
| 7 | PA9 → adapter → USB → `rtt.py` reads them all, stops the clock, compares | the adapter + the Mac |

`main.c` only calls `app_init(&huart1)`; the main loop is empty.

## Settings and wiring

The project was made from step 00's `.ioc` without the ADC (#62). HSI 16 MHz, no PLL. USART1 115200 8N1. RX: DMA2
Stream 2, channel 4, normal mode, bytes. TX: DMA2 Stream 7, channel 4, normal mode, bytes. NVIC: USART1 (the IDLE event
and the end of a transmit come through it), DMA2 Stream 2, DMA2 Stream 7.

| Black Pill | USB-UART adapter (CH340) |
|---|---|
| PA9 (USART1_TX) | RX |
| PA10 (USART1_RX) | TX |
| GND | GND |

## Checked on the board

`rtt.py` at 115200, nothing lost or wrong in any run:

| Packet | Packets | RTT min / avg / max | Of it the bytes on the wire, there and back |
|---|---|---|---|
| 32 bytes (default) | 1000 | 6.23 / 6.51 / 9.44 ms | 5.56 ms |
| 1 byte | 2000 | 2.39 / 2.66 / 6.24 ms | 0.17 ms |
| 64 bytes | 300 | 12.10 / 12.33 / 13.00 ms | 11.11 ms |

A second run of the default, from CubeIDE's own terminal (Window → Show View → Terminal → Local Terminal), gave
6.28 / 6.54 / 9.54 ms:

![rtt.py's output in CubeIDE's terminal: 1000 packets of 32 bytes, 0 lost, RTT min 6.28 avg 6.54 max 9.54 ms](rtt-terminal.png)

With 32 bytes and more most of the RTT is the bytes' time on the wire. With 1 byte the other ~2.5 ms (on average) are
spent outside the wire; the USB adapter and the macOS driver look like the main part (not measured separately). The project
builds without warnings.

## Working with the step

STM32CubeIDE: File → Open Projects from File System → this folder; Run. Close every serial monitor on the adapter's
port (one program at a time), then:
```
python3 rtt.py /dev/cu.usbserial-1120                # 1000 packets of 32 bytes
python3 rtt.py /dev/cu.usbserial-1120 -s 1 -n 5000   # 5000 packets of 1 byte
```
`rtt.py` needs pyserial (`pip install pyserial`; PlatformIO's `~/.platformio/penv/bin/python` has it).

## Notes

- **The echo starts inside the interrupt,** in the callback, so it doesn't wait for the main loop. The work there is
  short: a `memcpy()` of at most 64 bytes and two calls that only set up the DMA.
- **One packet at a time.** The script sends the next packet only after the echo. A packet arriving while the previous
  echo is still going out would make `HAL_UART_Transmit_DMA()` return `HAL_BUSY`, and that echo would be lost (not
  checked in the code). In normal mode, bytes arriving between IDLE and the restart of the receive would be lost too;
  with the script waiting there are none.
- **At most 64 bytes per packet** (`-s 64`): a longer one fills `s_rx_buf`, comes back in two pieces, and the second
  piece meets the busy transmit. A pause longer than one character time inside a packet splits it the same way; none
  of the 3,300 packets above was split.
- **A receive error stops the echo:** after an overrun or a framing error HAL ends the reception and nothing starts it
  again until a reset. Not seen in the runs above.
- **Lower RTT:** at 115200 the wire time dominates, so smaller packets or a higher baud rate cut the RTT. For 57600,
  change USART1's baud rate in CubeMX and run `rtt.py -b 57600`.
