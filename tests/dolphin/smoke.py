# Scripted smoke test for the Wii build, run inside dolphin-felk-riftwii (see run.sh).
# Drives the emulated Wii Remote and GameCube pad, saves PNGs into $BS_OUT and checks
# that each step changed the picture. The result goes to $BS_OUT/result.txt.
import os
import struct
import zlib

from dolphin import controller, event

OUT = os.environ["BS_OUT"]
log = open(os.path.join(OUT, "result.txt"), "w", buffering=1)


def png(path, w, h, rgb):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data))

    rows = b"".join(b"\0" + rgb[y * w * 3 : (y + 1) * w * 3] for y in range(h))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(rows, 6)) + chunk(b"IEND", b""))


async def wait(frames):
    for _ in range(frames):
        await event.frameadvance()


async def shot(name):
    w, h, data = await event.framedrawn()
    bpp = len(data) // (w * h)
    rgb = bytes(data) if bpp == 3 else b"".join(data[i : i + 3] for i in range(0, len(data), bpp))
    png(os.path.join(OUT, name + ".png"), w, h, rgb)
    return w, h, rgb


def changed(a, b):
    """How many of every 7th pixel differ between two screenshots."""
    return sum(a[2][i : i + 3] != b[2][i : i + 3] for i in range(0, len(a[2]), 21))


def menu_open(shot_):
    """The options panel is a flat (48, 48, 48) box over most of the screen."""
    pix = shot_[2]
    n = sum(pix[i : i + 3] == b"\x30\x30\x30" for i in range(0, len(pix), 21))
    return n * 21 > len(pix) * 0.3


def check(name, ok, detail=""):
    log.write("%s %s %s\n" % ("PASS" if ok else "FAIL", name, detail))


park = None  # where to keep the pointer while buttons are pressed (-1..1), or None


async def hold(buttons, frames, after=20, pad=controller.set_wiimote_buttons):
    for i in range(frames + after):
        pad(0, buttons if i < frames else {})
        if park:
            controller.set_wiimote_pointer(0, *park)
        await event.frameadvance()


await wait(300)
start = await shot("01-start")
check("boot", len(set(start[2][::997])) > 2, "%dx%d" % start[:2])
await wait(600)  # the info label has faded out
idle = await shot("02-idle")

for b in ("B", "One", "Two", "Up", "Down", "Left", "Right", "Plus"):
    await hold({b: True}, 4, 8)
mash = await shot("03-wiimote-mash")
check("wiimote buttons spawn figures", changed(idle, mash) > 300, str(changed(idle, mash)))

controller.set_wiimote_pointer(0, -0.6, 0.6)
await wait(20)
pointer = await shot("04-pointer")
check("pointer moves the cursor", changed(mash, pointer) > 5, str(changed(mash, pointer)))
await hold({"A": True}, 4, 10)
for i in range(30):
    controller.set_wiimote_pointer(0, -0.6 + i * 0.04, 0.6 - i * 0.03)
    controller.set_wiimote_buttons(0, {"A": True})
    await event.frameadvance()
await hold({}, 1, 20)
drag = await shot("05-drag")
check("click and drag draws", changed(pointer, drag) > 30, str(changed(pointer, drag)))

for b in ("B", "X", "Y", "Up", "Left"):
    await hold({b: True}, 4, 8, controller.set_gc_buttons)
gc = await shot("06-gamecube-mash")
check("gamecube buttons spawn figures", changed(drag, gc) > 100, str(changed(drag, gc)))

await hold({"One": True, "Two": True}, 150, 30)  # screenshot gesture
await wait(600)  # writing the PNG to SD stalls the game for a while

park = (0.0, -0.95)  # below the rows: hovering a row would select it
await hold({}, 0, 20)
await hold({"Plus": True, "Minus": True}, 260, 20)
menu = await shot("07-options")
check("+ and - open the options", menu_open(menu))
await hold({"Down": True}, 8, 10)
await hold({"Right": True}, 8, 10)
menu2 = await shot("08-options-changed")
check("options rows change", menu_open(menu2) and changed(menu, menu2) > 30, str(changed(menu, menu2)))
for _ in range(9):  # from row 1 down to "OK (save)"
    await hold({"Down": True}, 8, 10)
await hold({"A": True}, 8, 30)
closed = await shot("09-options-closed")
check("OK closes the options", menu_open(menu2) and not menu_open(closed))

for _ in range(70):
    controller.set_wiimote_buttons(0, {"Home": True})
    await event.frameadvance()
await shot("10-home-held")
log.write("HOLDING-HOME\n")
for _ in range(100):  # the game leaves after two seconds; the script stops with it
    controller.set_wiimote_buttons(0, {"Home": True})
    await event.frameadvance()
controller.set_wiimote_buttons(0, {})
await wait(120)
log.write("DONE\n")
