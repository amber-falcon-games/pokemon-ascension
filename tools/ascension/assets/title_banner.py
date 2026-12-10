#!/usr/bin/env python3
"""Draw the "ASCENSION" title banner (A19, D083) in Emerald's banner style.

Writes graphics/title_screen/emerald_version.png (the file the title screen
already loads, kept under the same name so no engine path changes): a
128x32 8bpp sprite sheet using the original 16-grey palette, index 0
transparent.

Style, matched to Emerald's "EMERALD" lettering: upright, heavy, rounded
capitals (Inter Black, SIL Open Font License, with corners rounded) set on an
arch, each letter tilted to follow it and overlapping its neighbours; white
faces with grey edge pixels for smooth curves; one pixel of near-black outline.

Usage: title_banner.py [--out PATH] [--preview PATH]
"""
import argparse
import math
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

FONT = "/usr/share/fonts/opentype/inter/Inter-Black.otf"
W, H = 128, 32
SS = 8                      # supersampling
TEXT = "ASCENSION"
CAP = 15                    # cap height, pixels
ARCH = 5                    # how much higher the middle sits than the ends
TILT = 14                   # degrees of tilt for the end letters
TRACK = -1.5                # pixels between letters (negative: overlap)
ROUND = 0.35                # corner rounding (blur radius, in pixels)
SQUASH = 1.04               # horizontal scale, to fit nine letters
# Emerald's banner palette, unchanged (index: rgb).
PAL = [(255, 74, 238), (156, 156, 156), (90, 90, 90), (222, 222, 222),
       (24, 16, 24), (74, 74, 74), (238, 238, 238), (41, 41, 41),
       (172, 172, 172), (106, 106, 106), (189, 189, 189), (139, 139, 139),
       (205, 205, 205), (123, 123, 123), (65, 57, 57), (255, 255, 255)]
OUTLINE = 4
GAP = 5                     # gaps narrower than about this fill with outline
# Edge coverage ramp: low coverage = dark grey, high = white.
RAMP = [(0.30, 2), (0.45, 13), (0.60, 11), (0.72, 8), (0.82, 12), (0.92, 6)]
WHITE = 15
BOTTOM_TINT = [(0.80, 3), (0.92, 10)]   # faint grey towards each letter's base


def glyph(c, font):
    """Supersampled, corner-rounded mask of one letter, cropped."""
    box = font.getbbox(c)
    w, h = box[2] - box[0] + 4 * SS, box[3] - box[1] + 4 * SS
    im = Image.new("L", (w, h), 0)
    ImageDraw.Draw(im).text((2 * SS - box[0], 2 * SS - box[1]), c, font=font, fill=255)
    im = im.resize((int(w * SQUASH), h), Image.LANCZOS)
    # Round the corners: blur and re-threshold.
    im = im.filter(ImageFilter.GaussianBlur(SS * ROUND)).point(lambda v: 255 if v > 128 else 0)
    return im


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--out", default="graphics/title_screen/emerald_version.png")
    ap.add_argument("--preview")
    a = ap.parse_args()

    font = ImageFont.truetype(FONT, int(CAP * SS / 0.727))  # Inter cap height ~0.727 em
    glyphs = [glyph(c, font) for c in TEXT]
    widths = [g.width - 4 * SS * SQUASH for g in glyphs]
    total = sum(widths) + TRACK * SS * (len(TEXT) - 1)
    cover = Image.new("L", (W * SS, H * SS), 0)
    base = Image.new("L", (W * SS, H * SS), 0)     # 0 top .. 255 bottom of each letter
    x = (W * SS - total) / 2
    n = len(TEXT)
    for i, g in enumerate(glyphs):
        t = (i - (n - 1) / 2) / ((n - 1) / 2)        # -1 .. 1
        cx = x + widths[i] / 2
        lift = ARCH * (1 - t * t)
        angle = -TILT * t                            # PIL: positive = anticlockwise
        cy = (H / 2 + 1.5 - lift) * SS
        grad = Image.linear_gradient("L").resize(g.size)
        r = g.rotate(angle, resample=Image.BICUBIC, expand=True)
        gr = grad.rotate(angle, resample=Image.BICUBIC, expand=True)
        px, py = int(cx - r.width / 2), int(cy - r.height / 2)
        cover.paste(255, (px, py), r)
        base.paste(gr, (px, py), r)
        x += widths[i] + TRACK * SS

    cov = np.array(cover.resize((W, H), Image.BOX)) / 255.0
    bas = np.array(base.resize((W, H), Image.BOX)) / 255.0
    inside = cov >= RAMP[0][0]
    out = np.zeros((H, W), np.uint8)
    for y in range(H):
        for xx in range(W):
            v = cov[y, xx]
            if not inside[y, xx]:
                continue
            idx = WHITE
            for th, k in RAMP:
                if v >= th:
                    idx = k
            if v >= 0.97:
                idx = WHITE
                b = bas[y, xx] / max(v, 1e-3)
                for th, k in BOTTOM_TINT:
                    if b >= th:
                        idx = k
            out[y, xx] = idx
    # Fill narrow gaps between letters with outline (a 5x5 closing), as
    # Emerald's letters sit in one shared black outline.
    ins = Image.fromarray((inside * 255).astype(np.uint8))
    closed = np.array(ins.filter(ImageFilter.MaxFilter(GAP)).filter(ImageFilter.MinFilter(GAP))) > 0
    out[closed & ~inside] = OUTLINE
    # One-pixel near-black outline around the letters.
    for y in range(H):
        for xx in range(W):
            if inside[y, xx]:
                continue
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    Y, X = y + dy, xx + dx
                    if 0 <= Y < H and 0 <= X < W and inside[Y, X]:
                        out[y, xx] = OUTLINE
    img = Image.fromarray(out, "P")
    img.putpalette([c for rgb in PAL for c in rgb])
    img.save(a.out)
    if a.preview:
        rgb = np.array([PAL[v] for v in out.flat], np.uint8).reshape(H, W, 3)
        rgb[out == 0] = (255, 0, 255)
        Image.fromarray(rgb).resize((W * 8, H * 8), Image.NEAREST).save(a.preview)


if __name__ == "__main__":
    main()
