#!/usr/bin/env python3
"""Draws the app icon: writes the .iconset PNGs into the folder given as the argument."""
import math, os, struct, sys, zlib

out_dir = sys.argv[1]

FONT = {
    'S': ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    'A': ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    '3': ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
}

def make_png(size):
    rows = bytearray()
    cx = (size - 1) * 0.5
    cy = (size - 1) * 0.5
    rad = size * 0.44
    ring_outer = size * 0.34
    ring_inner = size * 0.25
    corner = size * 0.21
    margin = size * 0.06
    box_min = margin
    box_max = size - 1 - margin

    for y in range(size):
        rows.append(0)
        for x in range(size):
            # Rounded square SDF
            qx = max(abs(x - cx) - ((box_max - box_min) * 0.5 - corner), 0.0)
            qy = max(abs(y - cy) - ((box_max - box_min) * 0.5 - corner), 0.0)
            dist = math.hypot(qx, qy) - corner
            if dist > 1.0:
                rows.extend((0, 0, 0, 0))
                continue

            alpha = int(max(0.0, min(1.0, 0.8 - dist)) * 255)
            t = y / max(1, size - 1)
            r = int(16 + 18 * (1.0 - t))
            g = int(72 + 52 * (1.0 - t))
            b = int(190 + 55 * (1.0 - t))

            # Subtle border highlight
            if -size * 0.03 <= dist <= 0.0:
                r = min(255, r + 40)
                g = min(255, g + 55)
                b = min(255, b + 60)

            # Gold ring
            d_ring = math.hypot(x - cx, y - cy)
            if ring_inner <= d_ring <= ring_outer:
                shade = 1.0 - 0.25 * ((y - cy) / max(1.0, ring_outer))
                r = int(min(255, 250 * shade))
                g = int(min(255, 200 * shade))
                b = int(min(255, 42 * shade))

            # Draw bold "SA3" in center
            gx = (x - cx) / size + 0.5
            gy = (y - cy) / size + 0.5
            text_w = 17.0
            text_h = 7.0
            scale_x = 0.34 / text_w
            scale_y = 0.22 / text_h
            tx = (gx - 0.5) / scale_x + text_w * 0.5
            ty = (gy - 0.5) / scale_y + text_h * 0.5
            if 0.0 <= tx < text_w and 0.0 <= ty < text_h:
                ci = int(tx)
                ri = int(ty)
                glyph = None
                lx = -1
                if 0 <= ci < 5:
                    glyph, lx = FONT['S'], ci
                elif 6 <= ci < 11:
                    glyph, lx = FONT['A'], ci - 6
                elif 12 <= ci < 17:
                    glyph, lx = FONT['3'], ci - 12
                if glyph is not None and glyph[ri][lx] == '1':
                    r, g, b = 255, 255, 255

            rows.extend((r, g, b, alpha))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)

    ihdr = struct.pack(">IIBBBBB", size, size, 8, 6, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(rows))) + chunk(b"IEND", b"")

specs = [
    ("icon_16x16.png", 16),
    ("icon_16x16@2x.png", 32),
    ("icon_32x32.png", 32),
    ("icon_32x32@2x.png", 64),
    ("icon_128x128.png", 128),
    ("icon_128x128@2x.png", 256),
    ("icon_256x256.png", 256),
    ("icon_256x256@2x.png", 512),
    ("icon_512x512.png", 512),
    ("icon_512x512@2x.png", 1024),
]
for fname, sz in specs:
    with open(os.path.join(out_dir, fname), "wb") as f:
        f.write(make_png(sz))
