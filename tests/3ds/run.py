#!/usr/bin/env python3
"""3DS smoke test in Azahar.

Plays a scripted TAS movie (real HID button and touch input) into babysmash-3ds.3dsx and
captures the Azahar window every second (macOS, needs screen recording permission for
the terminal). Look at the PNGs: figures after the button presses, a trail after the
touch drag, the options panel, then the exit bar.

    tests/3ds/run.py [babysmash-3ds.3dsx] [outdir]
"""

import os
import struct
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from capture import capture, fresh_dir  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ROM = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "babysmash-3ds.3dsx"))
OUT = os.path.abspath(sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "test-out", "3ds"))
AZAHAR = os.environ.get("AZAHAR", "/Applications/Azahar.app")
SECONDS = 45

# PadState bits (core/hle/service/hid)
A, B, SELECT, START, RIGHT, LEFT, UP, DOWN, R, L, X, Y = (1 << i for i in range(12))
HZ = 234  # pad updates per second recorded in a movie

events = []  # (start_s, end_s, buttons, touch or None)


def press(t, buttons=0, dur=0.15, touch=None):
    events.append((t, t + dur, buttons, touch))


for i, b in enumerate((B, X, Y, UP, DOWN, LEFT, RIGHT, R)):
    press(8 + i * 0.5, b)
press(13, touch=(60, 60), dur=0.3)  # click on the bottom screen (320x240)
for i in range(30):  # touch drag
    press(14 + i * 0.05, touch=(40 + i * 8, 40 + i * 5), dur=0.05)
press(18, L | R, dur=4.0)  # options
press(23, DOWN)
press(24, RIGHT)
press(26, B)  # cancel
press(30, START, dur=4.0)  # hold to quit


def movie():
    entries = bytearray()
    for i in range(SECONDS * HZ):
        t = i / HZ
        buttons, touch = 0, None
        for start, end, b, tp in events:
            if start <= t < end:
                buttons |= b
                touch = tp or touch
        entries += struct.pack("<BHhh", 0, buttons, 0, 0)  # PadAndCircle
        entries += struct.pack("<BHHB", 1, *(touch or (0, 0)), 1 if touch else 0) + b"\0"  # Touch
    header = bytearray(256)
    header[:4] = b"CTM\x1b"
    struct.pack_into("<Q", header, 88, len(entries) // 14)  # input_count
    return bytes(header) + bytes(entries)


fresh_dir(OUT)
ctm = os.path.join(OUT, "input.ctm")
with open(ctm, "wb") as f:
    f.write(movie())
capture(AZAHAR, ["-w", "-p", ctm, ROM], ctm, OUT, SECONDS)
