#!/usr/bin/env python3
"""Makes every console's icon from art/icon.png, the icon of the Windows BabySmash!.

usage: make_icon.py [font file]    (needs Pillow and, for the wide icon, Rodin NTLG Bold)
"""

import os
import sys
from pathlib import Path

if len(sys.argv) > 1:
    os.environ["BANNER_FONT"] = sys.argv[1]
sys.dont_write_bytecode = True
from PIL import Image

from lockup import WHITE, ds_palette, lockup, square, trim

ROOT = Path(__file__).resolve().parent.parent
art = trim(Image.open(ROOT / "art/icon.png"))

lockup(128, 48, art, ("Baby", "Smash!")).save(ROOT / "icon.png")  # Homebrew Channel
square(art, 128).save(ROOT / "ports/wiiu/icon.png")
ds_palette(square(art, 32, 0)).save(ROOT / "ports/nds/icon.gif", transparency=0)
# these two formats cannot be transparent
square(art, 48, 0.02, WHITE).convert("RGB").save(ROOT / "ports/3ds/icon.png")
square(art, 256, 0.06, WHITE).convert("RGB").save(ROOT / "ports/switch/icon.jpg", quality=95)
# the Wii U splash screens, which cannot be transparent either
for name, size in (("tv-splash.png", (1280, 720)), ("drc-splash.png", (854, 480))):
    lockup(*size, art, ("Baby", "Smash!"), WHITE).convert("RGB").save(ROOT / "ports/wiiu" / name)
