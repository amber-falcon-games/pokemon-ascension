#!/usr/bin/env python3
"""Pokémon Ascension D082 (asset A20): the twin ancient altars of the opening montage, drawn in code.

One shared 32x32 design (a weathered stone altar seen from above at the usual three-quarter angle:
a symbol between two empty round recesses on its top, carvings on its front), two versions:
  magma: Omega symbol, mountain carvings, warm red-brown stone, dust at its foot (inland dig site)
  aqua:  Alpha symbol, wave carvings, cold blue-grey stone, moss and wet stone (sea cave)
Each sheet has 3 frames of 32x32 for sAnimTable_Standard: 0 dim (facing down), 1 lit (facing up:
the symbol and recesses glow), 2 dim (facing left/right). Writes, under graphics/object_events/:
  pics/misc/ascension_altar_<name>.png and palettes/ascension_altar_<name>.pal

  python3 -I tools/ascension/assets/altar_sprites.py [--preview DIR]   (from the repo root)
"""
import os
import sys

from PIL import Image

# Palette indices.
T, OUT, DARK, MID, LIGHT, HI, GROOVE, DEEP, GLOW1, GLOW2, GLOW3, ACC1, ACC2, CRACK = range(14)

PALETTES = {
    "magma": [(255, 0, 255), (40, 24, 24), (96, 56, 48), (136, 88, 72), (176, 128, 104), (208, 168, 136),
              (72, 40, 40), (32, 16, 16), (160, 48, 32), (232, 96, 40), (248, 208, 96),
              (168, 136, 96), (120, 96, 72), (64, 32, 32)],
    "aqua": [(255, 0, 255), (24, 32, 48), (64, 80, 104), (96, 112, 136), (136, 152, 176), (176, 192, 208),
             (40, 56, 80), (16, 24, 40), (32, 96, 160), (64, 176, 232), (200, 240, 248),
             (72, 128, 80), (48, 96, 64), (32, 40, 64)],
}

OMEGA = ["..####..",
         ".#....#.",
         "#......#",
         "#......#",
         "#......#",
         ".#....#.",
         "..#..#..",
         "###..###"]
ALPHA = ["........",
         ".##...#.",
         "#..#.#..",
         "#...#...",
         "#...#...",
         "#..#.#..",
         ".##...##",
         "........"]

TOP0, TOP1 = 8, 19      # the top face's rows
FRONT1 = 29             # the front face's last row
X0, X1 = 2, 29          # left and right edges


def draw(kind, lit):
    px = [[T] * 32 for _ in range(32)]

    def put(x, y, c):
        if 0 <= x < 32 and 0 <= y < 32:
            px[y][x] = c

    # Body: top face, a highlighted front edge, the front face; chipped corners.
    for y in range(TOP0, FRONT1 + 1):
        for x in range(X0, X1 + 1):
            if y < TOP1:
                c = LIGHT
            elif y == TOP1:
                c = HI
            else:
                c = MID if y < FRONT1 - 2 else DARK
            put(x, y, c)
    for (x, y) in [(X0, TOP0), (X0 + 1, TOP0), (X0, TOP0 + 1), (X1, TOP0), (X1 - 1, TOP0), (X1, TOP0 + 1),
                   (X1, FRONT1), (X0, FRONT1)]:
        put(x, y, T)
    # Weathering on the top: a lighter rim along the back edge, a few darker specks.
    for x in range(X0 + 2, X1 - 1):
        put(x, TOP0 + 1, HI)
    for (x, y) in [(5, 11), (26, 17), (16, 18), (10, 17), (22, 10)]:
        put(x, y, MID)
    # Outline.
    for y in range(32):
        for x in range(32):
            if px[y][x] == T and any(0 <= x + dx < 32 and 0 <= y + dy < 32 and px[y + dy][x + dx] not in (T, OUT)
                                     for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                px[y][x] = OUT
    # Two empty round recesses.
    for cx in (7, 24):
        cy = 14
        for y in range(cy - 3, cy + 4):
            for x in range(cx - 3, cx + 4):
                d = (x - cx) ** 2 + (y - cy) ** 2
                if d <= 6:
                    put(x, y, (GLOW1 if lit else DEEP) if d <= 2 else GROOVE)
                elif d <= 10:
                    put(x, y, DARK if y < cy else HI)
        if lit:
            put(cx, cy, GLOW2)
    # The symbol, carved between them.
    glyph = OMEGA if kind == "magma" else ALPHA
    gx, gy = 12, 10
    for j, row in enumerate(glyph):
        for i, ch in enumerate(row):
            if ch == "#":
                put(gx + i, gy + j, GLOW3 if lit else GROOVE)
    if lit:
        for j, row in enumerate(glyph):
            for i, ch in enumerate(row):
                if ch != "#":
                    continue
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    x, y = gx + i + dx, gy + j + dy
                    if 0 <= y < 32 and px[y][x] in (LIGHT, HI, MID):
                        px[y][x] = GLOW2 if (dx, dy) in ((0, 1), (1, 0)) else GLOW1
    # Carvings on the front face.
    if kind == "magma":
        # Three mountains, the middle one tallest.
        for base_x, half, height in ((5, 4, 4), (15, 5, 6), (25, 4, 4)):
            top = 27 - height
            for k in range(height + 1):
                put(base_x - (k * half) // height, top + k, GROOVE)
                put(base_x + 1 + (k * half) // height, top + k, GROOVE)
            put(base_x, top, GROOVE); put(base_x + 1, top, GROOVE)
        for x in range(X0 + 1, X1):
            put(x, 27, GROOVE)
    else:
        # Two rows of waves.
        wave = [0, 1, 1, 0, 0, -1, -1, 0]
        for row_y in (23, 26):
            for x in range(X0 + 1, X1):
                put(x, row_y + wave[(x + (row_y // 3)) % 8] // 1, GROOVE)
    # Cracks: one down the front, one across the top.
    for (x, y) in [(20, 20), (21, 21), (21, 22), (22, 23), (22, 24)]:
        put(x, y, CRACK)
    for (x, y) in [(27, 11), (26, 12), (27, 13)]:
        put(x, y, DARK)
    # The setting.
    if kind == "magma":
        # Dust and loose stones heaped at its foot, left and right.
        for (x, y, c) in [(1, 28, ACC1), (2, 29, ACC2), (3, 30, ACC1), (4, 30, ACC2), (1, 30, ACC2), (0, 29, ACC1),
                          (28, 30, ACC1), (29, 29, ACC2), (30, 30, ACC1), (31, 29, ACC2), (27, 31, ACC2),
                          (9, 30, ACC2), (10, 30, ACC1), (23, 30, ACC2)]:
            put(x, y, c)
    else:
        # Moss on the top's corners and down the front; wet, darker stone at the waterline.
        for (x, y) in [(4, 9), (5, 9), (3, 10), (4, 10), (27, 18), (26, 18), (28, 17), (3, 20), (3, 21),
                       (4, 21), (28, 22), (28, 23), (27, 23), (16, 9), (17, 9)]:
            put(x, y, ACC1)
        for (x, y) in [(4, 11), (3, 22), (28, 24), (16, 10)]:
            put(x, y, ACC2)
        for x in range(X0 + 1, X1):
            if px[FRONT1 - 1][x] in (MID, DARK, GROOVE):
                px[FRONT1 - 1][x] = DARK
            if px[FRONT1][x] in (MID, DARK):
                px[FRONT1][x] = ACC2 if x % 5 == 0 else DARK
    return px


def build(kind, root, preview=None):
    sheet = Image.new("P", (96, 32))
    flat = []
    for c in PALETTES[kind] + [(0, 0, 0)] * (16 - len(PALETTES[kind])):
        flat.extend(c)
    sheet.putpalette(flat + [0] * (768 - len(flat)))
    for f, lit in enumerate((False, True, False)):
        px = draw(kind, lit)
        for y in range(32):
            for x in range(32):
                sheet.putpixel((f * 32 + x, y), px[y][x])
    pic = os.path.join(root, "graphics/object_events/pics/misc/ascension_altar_%s.png" % kind)
    sheet.save(pic, transparency=0)
    pal = os.path.join(root, "graphics/object_events/palettes/ascension_altar_%s.pal" % kind)
    with open(pal, "w", newline="\r\n") as fh:
        fh.write("JASC-PAL\n0100\n16\n")
        for c in PALETTES[kind] + [(0, 0, 0)] * (16 - len(PALETTES[kind])):
            fh.write("%d %d %d\n" % c)
    if preview:
        sheet.convert("RGB").resize((96 * 8, 32 * 8), Image.NEAREST).save(os.path.join(preview, "altar_%s.png" % kind))


if __name__ == "__main__":
    root = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
    preview = sys.argv[sys.argv.index("--preview") + 1] if "--preview" in sys.argv else None
    for kind in ("magma", "aqua"):
        build(kind, root, preview)
