#!/usr/bin/env python3
"""Flapping at several sizes on the robot, one after the other, to compare them
(the size is how far the servos turn on each step; see kFlappingSize in
src/core/include/zowi/robot_commands.h). Default sizes: 10, 20 and 30.

Needs pyserial and a free port: close the app first (only one program can hold it).
Opening the port resets the robot, so it waits 5 s before the first command.

Sends the same protocol the app uses: "M 12 <period> <size>\r" (12 = flapping left,
period 1000 ms = medium speed), lets it run, then "S\r" (stop) and a pause.
Usage: python3 flapping_test.py [port] [seconds per size] [sizes, e.g. 5,10,15]
"""
import sys
import time

import serial

PORT = sys.argv[1] if len(sys.argv) > 1 else "/dev/ttyUSB0"
SECONDS = float(sys.argv[2]) if len(sys.argv) > 2 else 5.0
BAUD = 115200          # usb_baud in config.json
SIZES = [int(x) for x in sys.argv[3].split(",")] if len(sys.argv) > 3 else [10, 20, 30]
MOVE_ID = 12           # flapping left
PERIOD_MS = 1000       # medium speed

with serial.Serial(PORT, BAUD, timeout=0.2) as link:
    print(f"Opened {PORT}; waiting for Zowi to start...", flush=True)
    time.sleep(5)      # opening the port resets the robot
    link.reset_input_buffer()
    for size in SIZES:
        command = f"M {MOVE_ID} {PERIOD_MS} {size}\r"
        print(f"Flapping, size {size} for {SECONDS:.0f} s  ({command.strip()})", flush=True)
        link.write(command.encode())
        time.sleep(SECONDS)
        link.write(b"S\r")
        print("  stop", flush=True)
        time.sleep(2.5)
print("Done.")
