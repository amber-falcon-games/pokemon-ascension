#!/usr/bin/env python3
"""Render a map layout to PNG (Pokémon Ascension F035 map tooling).

Usage:
  maprender.py LAYOUT_ID OUT.png [--grid] [--collision]
  maprender.py --metatiles PRIMARY SECONDARY OUT.png   (sheet of a tileset pair's metatiles, numbered)

Reads data/layouts/layouts.json, the tilesets' tiles.png, metatiles.bin and palettes. --grid draws a
16-px grid with coordinates every 5 tiles; --collision tints impassable blocks red.
"""
import json, os, struct, sys
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
NUM_TILES_PRIMARY = 512
NUM_METATILES_PRIMARY = 512


def tileset_dir(symbol):
    hdr = open(os.path.join(ROOT, "src/data/tilesets/headers.h")).read()
    i = hdr.index("const struct Tileset %s =" % symbol)
    block = hdr[i:hdr.index("};", i)]
    mt_sym = block.split(".metatiles = ")[1].split(",")[0].strip()
    g = open(os.path.join(ROOT, "src/data/tilesets/metatiles.h")).read()
    j = g.index(mt_sym + "[]")
    line = g[j:g.index("\n", j)]
    return os.path.join(ROOT, os.path.dirname(line.split('"')[1]))


def read_pal(path):
    lines = open(path).read().split("\n")
    cols = []
    for l in lines[3:19]:
        r, g, b = (int(x) for x in l.split())
        cols.append((r, g, b))
    return cols


class Tileset:
    def __init__(self, symbol):
        self.dir = tileset_dir(symbol)
        img = Image.open(os.path.join(self.dir, "tiles.png"))
        self.tiles_img = img
        self.ntiles = (img.width // 8) * (img.height // 8)
        self.metatiles = open(os.path.join(self.dir, "metatiles.bin"), "rb").read()
        self.attrs = open(os.path.join(self.dir, "metatile_attributes.bin"), "rb").read()
        self.pals = []
        for i in range(16):
            p = os.path.join(self.dir, "palettes", "%02d.pal" % i)
            self.pals.append(read_pal(p) if os.path.exists(p) else [(0, 0, 0)] * 16)

    def tile_pixels(self, idx):
        w = self.tiles_img.width // 8
        x, y = (idx % w) * 8, (idx // w) * 8
        return [[self.tiles_img.getpixel((x + i, y + j)) & 0xF for i in range(8)] for j in range(8)]


class Pair:
    def __init__(self, prim, sec):
        self.p, self.s = Tileset(prim), Tileset(sec)
        self.cache = {}

    def pal(self, n):
        return (self.p if n < 6 else self.s).pals[n]

    def tile(self, idx):
        if idx < NUM_TILES_PRIMARY:
            return self.p.tile_pixels(idx) if idx < self.p.ntiles else None
        idx -= NUM_TILES_PRIMARY
        return self.s.tile_pixels(idx) if idx < self.s.ntiles else None

    def metatile_entries(self, mid):
        ts, m = (self.p, mid) if mid < NUM_METATILES_PRIMARY else (self.s, mid - NUM_METATILES_PRIMARY)
        data = ts.metatiles[m * 16:(m + 1) * 16]
        if len(data) < 16:
            return None
        return struct.unpack("<8H", data)

    def behavior(self, mid):
        ts, m = (self.p, mid) if mid < NUM_METATILES_PRIMARY else (self.s, mid - NUM_METATILES_PRIMARY)
        d = ts.attrs[m * 2:m * 2 + 2]
        return struct.unpack("<H", d)[0] if len(d) == 2 else 0

    def render_metatile(self, mid):
        if mid in self.cache:
            return self.cache[mid]
        im = Image.new("RGB", (16, 16), (255, 0, 255))
        ents = self.metatile_entries(mid)
        if ents:
            for layer in range(2):
                for q in range(4):
                    e = ents[layer * 4 + q]
                    t = self.tile(e & 0x3FF)
                    if t is None:
                        continue
                    hf, vf, pal = e & 0x400, e & 0x800, self.pal(e >> 12)
                    ox, oy = (q % 2) * 8, (q // 2) * 8
                    for j in range(8):
                        for i in range(8):
                            c = t[7 - j if vf else j][7 - i if hf else i]
                            if c == 0 and layer == 1:
                                continue
                            if c == 0 and layer == 0:
                                im.putpixel((ox + i, oy + j), pal[0])
                                continue
                            im.putpixel((ox + i, oy + j), pal[c])
        self.cache[mid] = im
        return im


def load_layout(lid):
    layouts = json.load(open(os.path.join(ROOT, "data/layouts/layouts.json")))["layouts"]
    for l in layouts:
        if l.get("id") == lid:
            return l
    raise KeyError(lid)


def render_layout(lid, out, grid=False, collision=False):
    l = load_layout(lid)
    pair = Pair(l["primary_tileset"], l["secondary_tileset"])
    w, h = l["width"], l["height"]
    blocks = struct.unpack("<%dH" % (w * h), open(os.path.join(ROOT, l["blockdata_filepath"]), "rb").read())
    im = Image.new("RGB", (w * 16, h * 16))
    d = ImageDraw.Draw(im, "RGBA")
    for y in range(h):
        for x in range(w):
            b = blocks[y * w + x]
            im.paste(pair.render_metatile(b & 0x3FF), (x * 16, y * 16))
            if collision and (b >> 10) & 3:
                d.rectangle([x * 16, y * 16, x * 16 + 15, y * 16 + 15], fill=(255, 0, 0, 70))
    if grid:
        for x in range(w):
            for y in range(h):
                d.rectangle([x * 16, y * 16, x * 16 + 16, y * 16 + 16], outline=(0, 0, 0, 40))
        for x in range(0, w, 5):
            for y in range(0, h, 5):
                d.text((x * 16 + 1, y * 16 + 1), "%d,%d" % (x, y), fill=(255, 255, 255, 255))
    scale = 2
    im = im.resize((im.width * scale, im.height * scale), Image.NEAREST)
    im.save(out)


def render_sheet(prim, sec, out):
    pair = Pair(prim, sec)
    ids = list(range(0, NUM_METATILES_PRIMARY)) + list(range(512, 512 + len(pair.s.metatiles) // 16))
    cols = 16
    rows = (len(ids) + cols - 1) // cols
    cell = 40
    im = Image.new("RGB", (cols * cell, rows * cell), (40, 40, 40))
    d = ImageDraw.Draw(im)
    for n, mid in enumerate(ids):
        x, y = (n % cols) * cell, (n // cols) * cell
        im.paste(pair.render_metatile(mid).resize((32, 32), Image.NEAREST), (x, y))
        d.text((x, y + 30), "%X" % mid, fill=(255, 255, 0))
    im.save(out)


if __name__ == "__main__":
    a = sys.argv[1:]
    if a and a[0] == "--metatiles":
        render_sheet(a[1], a[2], a[3])
    elif len(a) >= 2:
        render_layout(a[0], a[1], "--grid" in a, "--collision" in a)
    else:
        print(__doc__)
        sys.exit(2)
