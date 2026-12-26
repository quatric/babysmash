# BabySmash for Wii, Wii U, 3DS, Switch and DS

**Version:** 0.4.2 · **Coder:** quatric

A homebrew port of Scott Hanselman's [BabySmash](https://github.com/shanselman/babysmash)
for five Nintendo consoles: let a baby mash every button and watch colourful shapes, letters and
numbers pop up with giggles. Written in C; all shapes and letters are drawn as vector triangles, so
there are no image assets. Sounds and the word list are the originals.

| Console | Toolchain | Video / audio | Input | Updates |
| --- | --- | --- | --- | --- |
| Wii | devkitPPC, libogc2 | GRRLIB, ASND | [libwiiinput](https://github.com/quatric/libwiiinput) | [libwiiupdate](https://github.com/quatric/libwiiupdate) |
| Wii U | devkitPPC, wut | SDL2 | [libwiiuinput](https://github.com/quatric/libwiiuinput) | [libwiiuupdate](https://github.com/quatric/libwiiuupdate) |
| 3DS | devkitARM, libctru | citro2d, NDSP (needs the DSP firmware dump) | buttons, circle pad, touch screen | [lib3dsupdate](https://github.com/quatric/lib3dsupdate) |
| Switch | devkitA64, libnx | SDL2 | [libswitchinput](https://github.com/quatric/libswitchinput) | [libswitchupdate](https://github.com/quatric/libswitchupdate) |
| DS / DSi | BlocksDS, libnds | the 3D engine, sound channels | buttons, touch screen | none yet |

## Build

```sh
git clone --recursive https://github.com/quatric/babysmash
export DEVKITPRO=/opt/devkitpro DEVKITPPC=$DEVKITPRO/devkitPPC DEVKITARM=$DEVKITPRO/devkitARM
./scripts/build_controller_portlibs.sh && ./scripts/build_grrlib.sh   # Wii only, once
make                    # Wii: boot.dol (apps/babysmash on the SD card)
make -C ports/wiiu      # babysmash-wiiu.wuhb  (sd:/wiiu/apps/)
make -C ports/3ds       # babysmash-3ds.3dsx   (sdmc:/3ds/)
make -C ports/switch    # babysmash-switch.nro (sdmc:/switch/)
make -f Makefile.nds    # DS / DSi: babysmash-nds.nds (BlocksDS; ports/nds/data is committed)
python3 scripts/nds_sounds.py   # only to regenerate ports/nds/data (11 kHz sounds) from data/
```

The 3DS draws the game on the touch screen (a touch is a click) and mirrors it on the top screen;
START held for two seconds quits, L and R together open the options. On the Switch the HOME button
belongs to the system, so a click of either stick stands in for it (hold it two seconds to quit).
The DS runs the game on the touch screen and shows the instructions on the top screen; text
is drawn with the tile layer and the options menu is shortened to fit. The DS 3D engine draws
2048 polygons a frame, so shapes are coarser than on the other consoles and the default is to keep
the newest 8 figures (at most 12). Sounds are 11 kHz, and there is no update check on the DS.
Screenshots are saved on the Wii and Wii U only. The ports are not tested on real hardware yet.

## Testing in emulators

| Console | Command | Emulator | Input |
| --- | --- | --- | --- |
| Wii | `DOLPHIN=.../DolphinQt tests/dolphin/run.sh` | dolphin-felk-riftwii | scripted Wii Remote and GameCube pad, checks itself |
| DS | `tests/nds/run.py` | melonDS | build with `EXTRA_DEFINES="-DBS_AUTOTEST -DBS_AUTOTEST_OPTIONS"` |
| 3DS | `tests/3ds/run.py` | Azahar | input movie |
| Wii U | `CEMU=... tests/wiiu/run.py` | Cemu | build with `EXTRA_CFLAGS=-DAUTOTEST` |
| Switch | `RYUJINX=... tests/switch/run.py` | Ryujinx | build with `EXTRA_CFLAGS=-DAUTOTEST` |

Except on the Wii, the scripts save window screenshots to `test-out/` to look at (macOS, with screen
recording permission). The test builds go to `test-out/autotest.*`; see the top of each script.

## What it does (ported from the original)

* Every press spawns a figure at a random spot with a bouncy random spin/scale-in (the original's
  Tweener easings), a blinking face and a sound. Figures fade over 20 s and only the newest 35
  are kept (both configurable).
* **USB keyboard**: letters and digits become big outlined letters/numbers; every other key makes
  a random shape (circle, oval, rectangle, hexagon, trapezoid, star, square, triangle, heart).
* **Controller buttons** have no letters, so mashing them types random characters (mostly letters,
  some digits, now and then a plain shape).
* Type a real word (2-15 letters from the original `Words.txt`) and its letters slide together
  into a row, and the word is spoken.
* Click a figure (A / left mouse) and it jiggles, snaps, throbs or spins and laughs.
* Click empty space and drag to leave a trail of discs (30 kept) with the bumblebee sound.
* Mouse wheel plays the rising / falling sounds and zooms the figure under the cursor.
* "BabySmash!" startup jingle, the info label (fades out after 10 seconds), `Hand` / `Arrow` fun cursors, `--fps` overlay.
* Options screen (below) with every setting of the original that makes sense on a Wii.

## Controllers

Same controller set as the GlowWii homebrew app, plus USB mouse and keyboard:

| Device | Pointer | Click | Mash (new figure) |
| --- | --- | --- | --- |
| Wiimote | IR pointer | A | B, 1, 2, +, -, D-pad (random chars) |
| Nunchuk | stick | (A) | Z, C |
| Classic Controller | sticks | A | B, X, Y, L/R/ZL/ZR, +, -, D-pad |
| GameCube pad | stick / C-stick | A | B, X, Y, L, R, Z, D-pad |
| Wii U Pro (libwupc) | sticks | A | as Classic |
| Wii U GamePad (libwiidrc) | sticks | A | as Classic (needs Wii U VC with patched fw.img) |
| DualShock 3 (libsicksaxis) | sticks | Cross | Circle, Square, Triangle, L/R, Start/Select, D-pad |
| USB mouse | mouse | left button | right / middle button (shape), wheel |
| USB keyboard | - | - | every key (letters and digits become glyphs) |

## Options and quitting

* **Options**: hold **Ctrl-Shift-Alt-O** for 3 seconds (keyboard), **+ and -** together (controllers)
  or **all three mouse buttons**. Settings: sounds (None / Laughter / Speech), cursor, force
  UPPERCASE letters (off = random case), faces, visual effects (blur / glow halos), clickless
  mouse drawing, fade away + seconds, clear-after count. Saved to `apps/babysmash/settings.cfg`.
  Navigate with D-pad / arrows / pointer, A / Enter select, B / Esc cancel.
* **Quit**: **Alt-F4**, or hold **HOME** (Wiimote / Classic / GamePad / PS button) or **Start**
  (GameCube) for two seconds. The Wii's front POWER / RESET buttons also work.

## Speech

The original speaks letters, colours, shapes and words with Windows text-to-speech. The Wii can't do
that, so the clips are synthesised with [espeak-ng](https://github.com/espeak-ng/espeak-ng) on a
computer and baked in:

* `data/speech.bin` (committed, ~1 MB) holds letters, digits, colours and shapes and is linked into
  `boot.dol`, so speech works out of the box.
* Dictionary words are spoken from `apps/babysmash/speech/words/*.bin` on the SD card / USB drive
  (1810 clips, ~44 MB). Release downloads and CI artifacts include them; without them a detected
  word plays the rising jingle instead.

Regenerate with `./scripts/gen_speech.sh` (pack) and `./scripts/gen_speech.sh --words`; both need
espeak-ng, ffmpeg and python3. `ENGINE=say` uses a macOS voice instead (nicer, but keep that result
private - Apple's voices can't be redistributed).

## Screenshots

Like Kid Pix for Wii, screenshots are numbered PNGs (`babysmash-001.png`, ...) in
`apps/babysmash/saves/` on the SD card (or the USB drive if there is no SD). Take one from the
options screen ("Save screenshot"), with **F12** / **Print Screen** on a keyboard, or by holding
**1 + 2** together on a controller for two seconds. The picture has only the shapes and letters -
no menu, cursor or toast - and a message says whether it was saved.

## Not ported (Windows-only)

Multi-monitor windows, transparent background, the keyboard hook / kiosk-mode window handling,
auto-update, font-family choice (letters use a built-in stroke font) and keyboard-language
localisation of spoken names (English only).

## Building

Needs devkitPro with devkitPPC and libogc2, plus a few portlibs built into `./portlibs`:

    ./scripts/build_controller_portlibs.sh   # libwiidrc, libwupc, libsicksaxis
    ./scripts/build_grrlib.sh                # GRRLIB
    make                                     # -> boot.dol and the compressed boot-xz.dol
    make dist                                # -> dist/apps/babysmash (copy `apps` to the SD card)

`make` also writes `boot-xz.dol`, the same program packed into a self-extracting `.dol` a fraction of the size; `make dist` packages it as `boot.dol`. The first build downloads and builds [dolxz](https://github.com/FIX94/dolxz), which needs a host C compiler and liblzma (Debian/Ubuntu: `apt-get install liblzma-dev pkg-config`; macOS: `brew install xz`). `make NO_DOLXZ=1` skips this and uses the plain `.dol`.

`scripts/make_icon.py` makes every console's icon from `art/icon.png`.

`make EXTRA_CFLAGS=-DAUTOTEST` builds a variant that fakes key presses and a click, handy for
checking rendering in Dolphin without a controller.

`scripts/prep_data.sh <path to a babysmash checkout>` regenerates `data/*.bin` (sounds converted
to raw 22.05 kHz mono, and the word list).

## Credits

Original game, sounds and word list: Scott Hanselman, MIT (see `LICENSE.babysmash`).
Speech: [espeak-ng](https://github.com/espeak-ng/espeak-ng) (GPL). Controller libraries: [libwiidrc](https://github.com/FIX94/libwiidrc),
[libwupc](https://github.com/FIX94/libwupc), [libsicksaxis](https://github.com/xerpi/libsicksaxis),
[GRRLIB](https://github.com/GRRLIB/GRRLIB).


---

## Contact

- Email: quatricsoftware@gmail.com
- Discord: https://discord.gg/GDsUqK498S

---

More open-source projects from [quatric software](https://quatricsoftware.com/).
