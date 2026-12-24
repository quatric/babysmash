#!/usr/bin/env python3
"""Switch smoke test in Ryujinx.

Runs a build with scripted input (make -C ports/switch EXTRA_CFLAGS=-DAUTOTEST) and
captures the window: figures, the options panel, a click on a figure, then exit.

    RYUJINX=/path/to/Ryujinx tests/switch/run.py [build.nro]
"""

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from capture import capture, fresh_dir  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ROM = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "test-out", "autotest.nro"))
OUT = os.path.join(ROOT, "test-out", "switch")
if not os.environ.get("RYUJINX"):
    sys.exit("set RYUJINX to the Ryujinx executable")

fresh_dir(OUT)
capture(os.environ["RYUJINX"], [ROM], ROM, OUT, 60)
