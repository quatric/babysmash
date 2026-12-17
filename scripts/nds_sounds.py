#!/usr/bin/env python3
"""Makes the DS's copies of the sounds: data/*.bin are 22.05 kHz mono 16-bit big-endian, the DS gets the
same files at 11.025 kHz (it has 4 MB of RAM, and its speaker has no use for more). Every clip is
low-passed (a Hann-windowed sinc) before every second sample is kept, so nothing aliases.

    python3 scripts/nds_sounds.py        -> ports/nds/data/*.bin

speech.bin is a pack (a big-endian count, then 24-byte entries of name[16], offset, length, then the
clips), so it is taken apart and built again with the new offsets. words.bin is a text list and is copied.
"""

import array
import math
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "data")
OUT = os.path.join(ROOT, "ports", "nds", "data")

TAPS = 23
CUTOFF = 0.45  # of the new rate: 4.96 kHz


def make_fir():
    mid = TAPS // 2
    fir = []
    for k in range(TAPS):
        x = k - mid
        sinc = 2 * CUTOFF if x == 0 else math.sin(2 * math.pi * CUTOFF * x) / (math.pi * x)
        fir.append(sinc * (0.5 - 0.5 * math.cos(2 * math.pi * k / (TAPS - 1))))
    gain = sum(fir)
    return [c / gain for c in fir]


FIR = make_fir()


def halve(be_bytes):
    """16-bit big-endian samples at the old rate -> 16-bit big-endian samples at half of it."""
    s = array.array("h")
    s.frombytes(be_bytes[: len(be_bytes) & ~1])
    if sys.byteorder == "little":
        s.byteswap()
    n = len(s)
    mid = TAPS // 2
    out = array.array("h")
    for i in range(0, n, 2):
        acc = 0.0
        lo = max(0, mid - i)
        hi = min(TAPS, n - i + mid)
        for k in range(lo, hi):
            acc += FIR[k] * s[i + k - mid]
        out.append(max(-32768, min(32767, int(round(acc)))))
    if sys.byteorder == "little":
        out.byteswap()
    return out.tobytes()


def main():
    os.makedirs(OUT, exist_ok=True)
    total = 0
    for name in sorted(os.listdir(SRC)):
        if not name.endswith(".bin"):
            continue
        with open(os.path.join(SRC, name), "rb") as f:
            data = f.read()
        if name == "words.bin":
            out = data
        elif name == "speech.bin":
            n = struct.unpack(">I", data[:4])[0]
            entries = []
            for i in range(n):
                key, off, length = struct.unpack(">16sII", data[4 + i * 24 : 4 + (i + 1) * 24])
                entries.append((key, halve(data[off : off + length])))
            head = 4 + n * 24
            table = struct.pack(">I", n)
            body = b""
            for key, clip in entries:
                table += struct.pack(">16sII", key, head + len(body), len(clip))
                body += clip
            out = table + body
        else:
            out = halve(data)
        with open(os.path.join(OUT, name), "wb") as f:
            f.write(out)
        total += len(out)
        print("%-32s %8d -> %8d" % (name, len(data), len(out)))
    print("total %d bytes" % total)


if __name__ == "__main__":
    main()
