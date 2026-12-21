#!/usr/bin/env python3
"""Round-trip time (RTT) of the board's UART echo.

Sends packets back to back: each packet goes out as soon as the previous echo is back, so the line stays busy.
Checks every echo byte for byte and prints the RTT statistics.

    python3 rtt.py /dev/cu.usbserial-1120                # 1000 packets of 32 bytes at 115200
    python3 rtt.py /dev/cu.usbserial-1120 -s 1 -n 5000   # 5000 packets of 1 byte

Needs pyserial (pip install pyserial; PlatformIO's Python has it).
"""
import argparse
import statistics
import time

import serial

parser = argparse.ArgumentParser(description="RTT of the board's UART echo")
parser.add_argument("port", help="the USB-UART adapter, e.g. /dev/cu.usbserial-1120")
parser.add_argument("-b", "--baud", type=int, default=115200)
parser.add_argument("-s", "--size", type=int, default=32, help="bytes per packet, 1..64 (the board's buffer)")
parser.add_argument("-n", "--count", type=int, default=1000, help="packets to send")
args = parser.parse_args()

port = serial.Serial(args.port, args.baud, timeout=0.5)   # no echo in 0.5 s = the packet is lost
port.reset_input_buffer()

rtts_ms = []
errors = 0
for i in range(args.count):
    packet = bytes((i + k) % 256 for k in range(args.size))   # different bytes in every packet
    start = time.perf_counter()
    port.write(packet)
    echo = port.read(args.size)   # waits for all the bytes or the timeout
    rtt_ms = (time.perf_counter() - start) * 1000
    if echo == packet:
        rtts_ms.append(rtt_ms)
    else:
        errors += 1
        port.reset_input_buffer()   # drop a late echo, so the next packet starts clean

wire_ms = 2 * args.size * 10 / args.baud * 1000   # 10 bits per byte (start + 8 data + stop), there and back
print(f"{args.count} packets of {args.size} bytes at {args.baud} baud, {errors} lost or wrong")
if rtts_ms:
    print(f"RTT ms: min {min(rtts_ms):.2f}  avg {statistics.mean(rtts_ms):.2f}  max {max(rtts_ms):.2f}")
    print(f"of it the bytes on the wire, there and back: {wire_ms:.2f} ms")
