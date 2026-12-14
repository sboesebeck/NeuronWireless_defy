#!/usr/bin/env python3
"""Writes the colour index map for the digital rain effect (led.mode 11) to one layer.

rain_setup.py PORT [LAYER_INDEX=9]

The firmware only animates the palette. Which key follows which of the 15 palette
entries is stored in this map: entry 1 + channel*5 + row, three channels, five rows
(see src/RainChannels.h). All columns of one channel rain together.
"""
import os, select, sys, termios, time

PORT = sys.argv[1]
LAYER = int(sys.argv[2]) if len(sys.argv) > 2 else 9
LEDS, KEYS, UG = 178, 35, 53
ROW_START = [0, 7, 14, 21, 27, 35]           # key LEDs of one side, row by row
COL_CHANNEL = [[0, 1, 2, 0, 2, 1, 0, 2], [1, 2, 0, 1, 0, 2, 1, 0]]


def focus(fd, line, timeout=10):
    data = (line + "\n").encode()
    while data:
        select.select([], [fd], [], 2)
        try:
            data = data[os.write(fd, data[:256]):]
        except BlockingIOError:
            pass
    buf, end = b"", time.time() + timeout
    while time.time() < end:
        if select.select([fd], [], [], 0.05)[0]:
            buf += os.read(fd, 8192)
            if buf.endswith(b"\r\n.\r\n") or buf == b".\r\n":
                return buf.decode().replace("\r", "")[:-2].strip()
    raise TimeoutError(f"no reply to: {line[:40]}")


def layer_map():
    m = [0] * LEDS
    for hand in (0, 1):
        for row in range(5):
            for col in range(ROW_START[row + 1] - ROW_START[row]):
                m[hand * KEYS + ROW_START[row] + col] = 1 + COL_CHANNEL[hand][col] * 5 + row
        for i in range(UG):                   # underglow: groups of five, mirrored on the right
            j = UG - 1 - i if hand else i
            m[2 * KEYS + hand * UG + i] = 1 + (j // 5 % 3) * 5 + j % 5
    return m


m = layer_map()
assert max(m) == 15 and m[:7] == [1, 6, 11, 1, 11, 6, 1] and m[27] == 5 and m[176:] == [0, 0]

fd = os.open(PORT, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
a = termios.tcgetattr(fd)
a[0] = a[1] = a[3] = 0
a[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
a[4] = a[5] = termios.B115200
termios.tcsetattr(fd, termios.TCSANOW, a)
termios.tcflush(fd, termios.TCIOFLUSH)

cur = focus(fd, "colormap.map").split()
assert len(cur) == 10 * LEDS, "unexpected colormap.map format"
new = cur[:LAYER * LEDS] + [str(v) for v in m] + cur[(LAYER + 1) * LEDS:]
focus(fd, "colormap.map " + " ".join(new))
ok = focus(fd, "colormap.map").split() == new
print("rain colour map written to layer index", LAYER, "-", "ok" if ok else "FAILED")
sys.exit(0 if ok else 1)
