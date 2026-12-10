#!/usr/bin/env python3
"""Draw the "ASCENSION" title banner (A19) in place of Emerald's version banner.

Writes graphics/title_screen/emerald_version.png (the file the title screen
already loads, kept under the same name so no engine path changes): a
128x32 8bpp sprite sheet using the original 16-grey palette, index 0
transparent. Letters are rasterised from Inter Display ExtraBold Italic (SIL Open Font
License), then given Emerald's chunky look: white face shaded to grey at the
bottom, a near-black inner outline and a dark-grey outer rim. The baseline
rises left to right, as the old "EMERALD" did.

Usage: title_banner.py [--out PATH] [--preview PATH]
"""
import argparse
from PIL import Image, ImageDraw, ImageFont

FONT = "/usr/share/fonts/opentype/inter/InterDisplay-ExtraBoldItalic.otf"
W, H = 128, 32
# Emerald's banner palette, unchanged (index: rgb).
PAL = [(255, 74, 238), (156, 156, 156), (90, 90, 90), (222, 222, 222),
       (24, 16, 24), (74, 74, 74), (238, 238, 238), (41, 41, 41),
       (172, 172, 172), (106, 106, 106), (189, 189, 189), (139, 139, 139),
       (205, 205, 205), (123, 123, 123), (65, 57, 57), (255, 255, 255)]
# Face shading, top to bottom (white -> light grey), by palette index.
FACE = [15, 15, 15, 6, 6, 3, 3, 12, 12, 10, 10, 8, 8, 1]
INNER, OUTER = 4, 5
TEXT = "ASCENSION"


def letter_mask(text, size, rise):
    font = ImageFont.truetype(FONT, size)
    big = Image.new("L", (W * 4, H * 4), 0)
    d = ImageDraw.Draw(big)
    # Measure total advance to centre the word.
    adv = [font.getlength(c) * 4 for c in text]
    track = 2 * 4
    total = sum(adv) + track * (len(text) - 1)
    x = (W * 4 - total) / 2
    big_font = ImageFont.truetype(FONT, size * 4)
    for i, c in enumerate(text):
        t = i / (len(text) - 1)
        y = (H * 4) / 2 - (size * 4) * 0.62 + (rise / 2 - rise * t) * 4
        d.text((x, y), c, font=big_font, fill=255)
        x += adv[i] + track
    return big.resize((W, H), Image.LANCZOS).point(lambda v: 255 if v > 110 else 0)


def grow(mask):
    px = mask.load()
    out = mask.copy()
    o = out.load()
    for y in range(H):
        for x in range(W):
            if px[x, y]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (-1, -1), (1, -1), (-1, 1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < W and 0 <= ny < H and px[nx, ny]:
                    o[x, y] = 255
                    break
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="graphics/title_screen/emerald_version.png")
    ap.add_argument("--preview")
    a = ap.parse_args()

    face = letter_mask(TEXT, 15, 6)
    inner = grow(face)
    outer = grow(inner)
    fp, ip, op = face.load(), inner.load(), outer.load()
    ys = [y for y in range(H) for x in range(W) if fp[x, y]]
    top, bot = min(ys), max(ys)

    img = Image.new("P", (W, H), 0)
    img.putpalette([c for rgb in PAL for c in rgb])
    out = img.load()
    for y in range(H):
        for x in range(W):
            if fp[x, y]:
                k = min(len(FACE) - 1, (y - top) * len(FACE) // (bot - top + 1))
                out[x, y] = FACE[k]
            elif ip[x, y]:
                out[x, y] = INNER
            elif op[x, y]:
                out[x, y] = OUTER
    img.save(a.out)
    if a.preview:
        rgb = img.convert("RGB")
        bg = Image.new("RGB", (W, H), (40, 70, 120))
        m = Image.new("L", (W, H), 0)
        m.putdata([255 if v else 0 for v in img.get_flattened_data()])
        bg.paste(rgb, (0, 0), m)
        bg.resize((W * 5, H * 5), Image.NEAREST).save(a.preview)


if __name__ == "__main__":
    main()
