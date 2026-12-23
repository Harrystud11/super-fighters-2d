#!/usr/bin/env python3
"""Generate icon.bmp (32x32, 24-bit BMP with magenta = transparent) for the ROM icon."""
import os
import struct

W = H = 32
MAGENTA = (255, 0, 255)
NAVY = (16, 14, 52)
BLUE = (44, 60, 160)
CYAN = (90, 210, 255)
YELLOW = (255, 220, 64)
RED = (230, 60, 80)
WHITE = (255, 255, 255)

px = [[MAGENTA for _ in range(W)] for _ in range(H)]


def put(x, y, c):
    if 0 <= x < W and 0 <= y < H:
        px[y][x] = c


def circle(cx, cy, r, c):
    for y in range(H):
        for x in range(W):
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                put(x, y, c)


def rect(x0, y0, w, h, c):
    for y in range(y0, y0 + h):
        for x in range(x0, x0 + w):
            put(x, y, c)


circle(16, 16, 15, NAVY)
circle(16, 16, 13, BLUE)
# star burst
for i in range(-11, 12):
    w = max(0, 4 - abs(i) // 3)
    if w:
        rect(16 + i, 16 - w, 1, 2 * w + 1, YELLOW)
for i in range(-11, 12):
    w = max(0, 4 - abs(i) // 3)
    if w:
        rect(16 - w, 16 + i, 2 * w + 1, 1, YELLOW)
circle(16, 16, 5, RED)
circle(16, 16, 3, WHITE)
# two little clashing fists
rect(6, 9, 5, 4, CYAN)
rect(21, 19, 5, 4, RED)
rect(7, 10, 3, 2, WHITE)
rect(22, 20, 3, 2, WHITE)

# 8-bit paletted BMP (ndstool needs a palette for the icon)
palette = []
for y in range(H):
    for x in range(W):
        c = px[y][x]
        if c not in palette:
            palette.append(c)
assert len(palette) <= 256
index = {c: i for i, c in enumerate(palette)}

row_size = (W + 3) & ~3
pixel_data = bytearray()
for y in range(H - 1, -1, -1):
    row = bytearray()
    for x in range(W):
        row.append(index[px[y][x]])
    row += bytes(row_size - len(row))
    pixel_data += row

pal_bytes = bytearray()
for i in range(256):
    r, g, b = palette[i] if i < len(palette) else (0, 0, 0)
    pal_bytes += bytes((b, g, r, 0))

offset = 14 + 40 + len(pal_bytes)
file_size = offset + len(pixel_data)
bmp = struct.pack("<2sIHHI", b"BM", file_size, 0, 0, offset)
bmp += struct.pack("<IiiHHIIiiII", 40, W, H, 1, 8, 0, len(pixel_data), 2835, 2835, len(palette), 0)
bmp += bytes(pal_bytes) + bytes(pixel_data)

root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
with open(os.path.join(root, "icon.bmp"), "wb") as f:
    f.write(bmp)
print("icon.bmp written", len(bmp), "bytes")
