#!/usr/bin/env python3
"""The port's icon, port/res/futuretanksr.png (256x256 RGBA): a tank's
silhouette on a rounded square, drawn here (nothing of the game's), for the
packages (the AppImage's desktop entry, the macOS app's icns, docs/PORT.md
"Packages").  Plain Python, no libraries:

  port/tools/make_icon.py [OUT]
"""
import os
import struct
import sys
import zlib

N = 256
BG = (24, 30, 38)
RIM = (70, 92, 64)
BODY = (150, 170, 110)
DARK = (88, 104, 66)
GLOW = (255, 150, 40)


def inside_round_rect(x, y, x0, y0, x1, y1, r):
    if x < x0 or x > x1 or y < y0 or y > y1:
        return False
    cx = min(max(x, x0 + r), x1 - r)
    cy = min(max(y, y0 + r), y1 - r)
    return (x - cx) ** 2 + (y - cy) ** 2 <= r * r


def shade(x, y):
    """the colour at the pixel's centre, or None (transparent)"""
    px, py = x + 0.5, y + 0.5
    if not inside_round_rect(px, py, 8, 8, N - 8, N - 8, 44):
        return None
    c = BG
    if not inside_round_rect(px, py, 16, 16, N - 16, N - 16, 38):
        c = RIM
    # the tracks
    if inside_round_rect(px, py, 40, 150, 216, 196, 22):
        c = DARK
        # the wheels
        for wx in range(62, 216, 33):
            if (px - wx) ** 2 + (py - 173) ** 2 <= 13 ** 2:
                c = BODY
    # the hull, sloped at the front
    if 52 <= px <= 204 and 122 <= py <= 152 and px - 52 >= (152 - py) * 0.6 and 204 - px >= (152 - py) * 0.6:
        c = BODY
    # the turret
    if inside_round_rect(px, py, 92, 92, 164, 126, 14):
        c = BODY
    # the barrel, and its muzzle's glow
    if 160 <= px <= 226 and 101 <= py <= 111:
        c = BODY
    if (px - 228) ** 2 + (py - 106) ** 2 <= 9 ** 2:
        c = GLOW
    return c


def png(rows):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    raw = b"".join(b"\0" + r for r in rows)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", N, N, 8, 6, 0, 0, 0)) +
            chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def main():
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                                             "..", "res", "futuretanksr.png")
    rows = []
    for y in range(N):
        r = bytearray()
        for x in range(N):
            # 4x4 samples a pixel: smooth edges
            acc = [0, 0, 0, 0]
            for sy in range(4):
                for sx in range(4):
                    c = shade(x + (sx - 1.5) / 4, y + (sy - 1.5) / 4)
                    if c:
                        acc[0] += c[0]
                        acc[1] += c[1]
                        acc[2] += c[2]
                        acc[3] += 1
            if acc[3]:
                r += bytes((acc[0] // acc[3], acc[1] // acc[3], acc[2] // acc[3], acc[3] * 255 // 16))
            else:
                r += b"\0\0\0\0"
        rows.append(bytes(r))
    with open(out, "wb") as f:
        f.write(png(rows))


if __name__ == "__main__":
    main()
