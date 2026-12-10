#!/usr/bin/env python3
"""Render a map's layout to a PNG from its tilesets, with its objects, warps and signs marked
(Pokémon Ascension: checking new maps without walking them in the emulator).

Usage: python3 -I tools/ascension/maps/render_map.py MAP|LAYOUT_ID OUT.png [--scale N]   (from the repo root)

Draws both metatile layers (bottom, then top) like the game, but not the "covered" layering
against sprites, animations or time-of-day tint. Marks: objects as red boxes with their index,
warps blue, signs and hidden items green, triggers yellow. Collision can be shown with --collision
(a dark cross on blocked tiles).
"""
import json
import re
import struct
import sys

from PIL import Image, ImageDraw

PRIMARY_TILES = 512
PRIMARY_METATILES = 512
PRIMARY_PALS = 6


def tileset_dir(name):
    src = open("src/data/tilesets/graphics.h").read() + open("src/graphics.c").read()
    short = name[len("gTileset_"):]
    for name in (short, short.replace("Frlg", "_Frlg") if not short.endswith("_Frlg") else short):
        m = re.search(r"gTilesetTiles_%s\[\] = \w+\(\"([^\"]+)/tiles\.png\"" % re.escape(name), src)
        if m:
            return m.group(1)
    raise KeyError(name)


def load_pal(path):
    lines = open(path).read().split("\n")[3:19]
    return [tuple(int(v) for v in l.split()) for l in lines if l.strip()]


def load_tileset(name):
    d = tileset_dir(name)
    tiles = Image.open(d + "/tiles.png")
    idx = list(tiles.getdata())
    w = tiles.width // 8
    count = (tiles.width // 8) * (tiles.height // 8)
    tilepix = []
    for t in range(count):
        tx, ty = t % w, t // w
        tilepix.append([idx[(ty * 8 + y) * tiles.width + tx * 8 + x] & 0xF for y in range(8) for x in range(8)])
    data = open(d + "/metatiles.bin", "rb").read()
    # FRLG primaries hold 640 metatiles and 640 tiles (Emerald 512); see PRIMARY_* below.
    metas = [struct.unpack("<8H", data[i:i + 16]) for i in range(0, len(data), 16)]
    pals = [load_pal(f"{d}/palettes/{i:02d}.pal") for i in range(16)]
    return tilepix, metas, pals


def render(map_name, out, scale=2, collision=False):
    # A layout id (LAYOUT_...) renders that layout alone, with no events.
    m = {"layout": map_name} if map_name.startswith("LAYOUT_") else json.load(open(f"data/maps/{map_name}/map.json"))
    lay = next(l for l in json.load(open("data/layouts/layouts.json"))["layouts"] if l.get("id") == m["layout"])
    w, h = lay["width"], lay["height"]
    raw = open(lay["blockdata_filepath"], "rb").read()
    blocks = struct.unpack("<%dH" % (w * h), raw[: w * h * 2])
    global PRIMARY_TILES, PRIMARY_METATILES, PRIMARY_PALS
    frlg = "Frlg" in lay["primary_tileset"]
    PRIMARY_TILES, PRIMARY_METATILES, PRIMARY_PALS = (640, 640, 7) if frlg else (512, 512, 6)
    ptiles, pmetas, ppals = load_tileset(lay["primary_tileset"])
    stiles, smetas, spals = load_tileset(lay["secondary_tileset"])
    pals = ppals[:PRIMARY_PALS] + spals[PRIMARY_PALS:]
    img = Image.new("RGB", (w * 16, h * 16))
    px = img.load()

    def tile(entry):
        t = entry & 0x3FF
        pix = ptiles[t] if t < PRIMARY_TILES else (stiles[t - PRIMARY_TILES] if t - PRIMARY_TILES < len(stiles) else [0] * 64)
        return pix, bool(entry & 0x400), bool(entry & 0x800), (entry >> 12) & 0xF

    for by in range(h):
        for bx in range(w):
            b = blocks[by * w + bx]
            mid = b & 0x3FF
            meta = pmetas[mid] if mid < PRIMARY_METATILES else (smetas[mid - PRIMARY_METATILES] if mid - PRIMARY_METATILES < len(smetas) else (0,) * 8)
            for layer in range(2):
                for q in range(4):
                    pix, hf, vf, pal = tile(meta[layer * 4 + q])
                    ox, oy = bx * 16 + (q % 2) * 8, by * 16 + (q // 2) * 8
                    for y in range(8):
                        for x in range(8):
                            c = pix[(7 - y if vf else y) * 8 + (7 - x if hf else x)]
                            if c == 0 and layer == 1:
                                continue
                            colour = pals[pal][c] if pal < len(pals) and c < len(pals[pal]) else (255, 0, 255)
                            if c == 0:
                                colour = pals[0][0]
                            px[ox + x, oy + y] = colour
    img = img.resize((w * 16 * scale, h * 16 * scale), Image.NEAREST)
    d = ImageDraw.Draw(img)
    s = 16 * scale

    def box(x, y, colour, label=None):
        d.rectangle([x * s + 1, y * s + 1, x * s + s - 2, y * s + s - 2], outline=colour, width=2)
        if label is not None:
            d.text((x * s + 3, y * s + 2), str(label), fill=colour)

    if collision:
        for by in range(h):
            for bx in range(w):
                if (blocks[by * w + bx] >> 10) & 3:
                    d.line([bx * s + 4, by * s + 4, bx * s + s - 4, by * s + s - 4], fill=(0, 0, 0), width=1)
                    d.line([bx * s + s - 4, by * s + 4, bx * s + 4, by * s + s - 4], fill=(0, 0, 0), width=1)
    for i, o in enumerate(m.get("object_events") or []):
        box(o["x"], o["y"], (255, 0, 0), i + 1)
    for e in m.get("warp_events") or []:
        box(e["x"], e["y"], (0, 80, 255))
    for e in m.get("bg_events") or []:
        box(e["x"], e["y"], (0, 200, 0))
    for e in m.get("coord_events") or []:
        box(e["x"], e["y"], (255, 220, 0))
    img.save(out)


if __name__ == "__main__":
    args = sys.argv[1:]
    scale = 2
    if "--scale" in args:
        i = args.index("--scale"); scale = int(args[i + 1]); del args[i:i + 2]
    col = "--collision" in args
    args = [a for a in args if a != "--collision"]
    render(args[0], args[1], scale, col)
