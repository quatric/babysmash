#!/usr/bin/env python3
"""Wii U smoke test in Cemu.

Runs a build with scripted input (make -C ports/wiiu EXTRA_CFLAGS=-DAUTOTEST) and
captures the window: figures, the options panel, a click on a figure, then exit.
After the game quits Cemu keeps showing the last frame: SDL asks for the HOME Menu and
waits for it, and Cemu has none. The screenshot lands on the emulated SD card.

    CEMU=/path/to/Cemu tests/wiiu/run.py [build.wuhb]
"""

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from capture import capture, fresh_dir  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ROM = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "test-out", "autotest.wuhb"))
OUT = os.path.join(ROOT, "test-out", "wiiu")
if not os.environ.get("CEMU"):
    sys.exit("set CEMU to the Cemu executable")

fresh_dir(OUT)
capture(os.environ["CEMU"], ["-g", ROM], ROM, OUT, 70)
