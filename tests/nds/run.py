#!/usr/bin/env python3
"""DS smoke test in melonDS.

The DS has no input replay in melonDS, so it runs a build with scripted taps and button
presses, and this captures the window:

    make -f Makefile.nds EXTRA_DEFINES="-DBS_AUTOTEST -DBS_AUTOTEST_OPTIONS"
    cp babysmash-nds.nds test-out/autotest.nds
    tests/nds/run.py test-out/autotest.nds
"""

import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
from capture import capture, fresh_dir  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
ROM = os.path.abspath(sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "test-out", "autotest.nds"))
OUT = os.path.join(ROOT, "test-out", "nds")

fresh_dir(OUT)
capture(os.environ.get("MELONDS", "/Applications/melonDS.app"), [ROM], ROM, OUT, 30)
