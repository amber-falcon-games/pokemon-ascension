#!/usr/bin/env python3
"""Pokémon Ascension F035b–g (D076): build the Echoes of the Forgotten map layouts.

Writes data/layouts/<Name>/map.bin and border.bin for the four outdoor shrine maps from the ASCII
plans below, copies the two cave layouts (Sleeping Vault from Altering Cave, Stillwater Hollow
from Marine Cave End) with their edits, and edits the existing routes that lead to them
(Dewford Town, Route 117, Route 112). Idempotent: run it again after editing a plan.

  python3 tools/ascension/maps/relic_maps.py

Legend (General tileset metatiles): T tree (2x2 pattern), . grass, , tall grass, ~ pond water
(edges added automatically), _ the pond's grass bank, s sand (Dewford), p platform/dirt patch.
"""
import json, os, struct

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

# Metatile ids (General primary), with collision (0/1) and elevation.
GRASS, TALL = 0x001, 0x00D
TREE = {(0, 0): 0x1D4, (1, 0): 0x1D5, (0, 1): 0x1DC, (1, 1): 0x1DD}
POND = dict(tl=0xB0, t=0xB1, tr=0xB2, l=0xB8, w=0xA1, r=0xBA, b=0x002)
SAND = 0x124        # Dewford secondary sand
DIRT = 0x121        # General: sandy ground (the Twin Shrine platforms)


def blk(m, coll=0, elev=3):
    return m | (coll << 10) | (elev << 12)


def build(plan):
    rows = [r for r in plan.strip("\n").split("\n")]
    h, w = len(rows), max(len(r) for r in rows)
    rows = [r.ljust(w, "T") for r in rows]
    out = [0] * (w * h)
    for y in range(h):
        for x in range(w):
            c = rows[y][x]
            if c == "T":
                v = blk(TREE[(x % 2, y % 2)], 1)
            elif c == ".":
                v = blk(GRASS)
            elif c == ",":
                v = blk(TALL)
            elif c == "s":
                v = blk(SAND)
            elif c == "p":
                v = blk(DIRT, 1)   # a platform: faced, never stood on
            elif c == "~":
                up = y > 0 and rows[y - 1][x] == "~"
                lf = x > 0 and rows[y][x - 1] == "~"
                rt = x < w - 1 and rows[y][x + 1] == "~"
                if not up and not lf:
                    m = POND["tl"]
                elif not up and not rt:
                    m = POND["tr"]
                elif not up:
                    m = POND["t"]
                elif not lf:
                    m = POND["l"]
                elif not rt:
                    m = POND["r"]
                else:
                    m = POND["w"]
                v = blk(m, 0, 1)
            elif c == "_":   # the grass bank under a pond
                v = blk(POND["b"])
            else:
                raise ValueError("bad plan char %r" % c)
            out[y * w + x] = v
    return w, h, out


def write_layout(name, w, h, blocks, border=None):
    d = os.path.join(ROOT, "data/layouts", name)
    os.makedirs(d, exist_ok=True)
    open(os.path.join(d, "map.bin"), "wb").write(struct.pack("<%dH" % len(blocks), *blocks))
    if border is None:
        border = [blk(TREE[(0, 0)], 1), blk(TREE[(1, 0)], 1), blk(TREE[(0, 1)], 1), blk(TREE[(1, 1)], 1)]
    open(os.path.join(d, "border.bin"), "wb").write(struct.pack("<4H", *border))


def read_layout(lid):
    for l in json.load(open(os.path.join(ROOT, "data/layouts/layouts.json")))["layouts"]:
        if l.get("id") == lid:
            p = os.path.join(ROOT, l["blockdata_filepath"])
            d = open(p, "rb").read()
            return l, p, list(struct.unpack("<%dH" % (len(d) // 2), d))
    raise KeyError(lid)


def set_blocks(lid, edits):
    l, p, b = read_layout(lid)
    for (x, y), v in edits.items():
        b[y * l["width"] + x] = v
    open(p, "wb").write(struct.pack("<%dH" % len(b), *b))


# ---- Hollow Grove (F035b): 24x20, joined to Route 101's west edge at rows 4 and 14 (unchanged).
# The ring of stones (objects) sits round the slab (object) at (12,10); its missing south-middle
# place is (12,11), the solution tile.
HOLLOW = """
TTTTTTTTTTTTTTTTTTTTTTTT
TTTTTTTTTTTTTTTTTTTTTTTT
TTTTTTTTTTTTTTTTTTTTTTTT
TTTTTTTTTTTTTTTTTTTTTTTT
TTTT,,,,TTTTTTT.........
TTTT,,,,,TTTTT...TTTTTTT
TTTT,,,,...........TTTTT
TTTTT,,.............TTTT
TTTTT................TTT
TTTTTT...............TTT
TTTTTT...............TTT
TTTTTT...............TTT
TTTTT................TTT
TTTTT,,...............TT
TTTT,,,,,...............
TTTT,,,,,,...........TTT
TTTTT,,,,,TTTT....TTTTTT
TTTTTTTTTTTTTTTTTTTTTTTT
TTTTTTTTTTTTTTTTTTTTTTTT
TTTTTTTTTTTTTTTTTTTTTTTT
"""

# ---- Whispering Grove (F035d): south of Dewford Town (20 wide), entered from Dewford's beach
# (its walkable bottom row, x 3-15). A pond with three pillars (objects) round it.
WHISPER = """
TTTsssssssssssssTTTT
TTTsssssssssssssTTTT
TTTT....ssss...TTTTT
TTT.......s.....TTTT
TT.......~~~~....TTT
TT,,....~~~~~~...TTT
TT,,....~~~~~~....TT
TT,,....~~~~~~....TT
TTT.....______....TT
TTT...............TT
TTTT,,..........,,TT
TTTTT,,,,.....,,,TTT
TTTTTTTTTTTTTTTTTTTT
TTTTTTTTTTTTTTTTTTTT
"""

# ---- Twin Shrine (F035e): south of Route 117, entered from its walkable bottom row (x 34-36,
# joined with offset 26 so they are this map's x 8-10). Two courtyards split by trees; each has
# three platforms (p) at y 6, 8, 10 (west x 5, east x 14).
TWIN = """
TTTTTTTT...TTTTTTTTTTT
TTTTTTTT...TTTTTTTTTTT
TTTT............TTTTTT
TTT..................T
TTT....TT..TT........T
TT.....TTTTTT........T
TT...p.TTTTTT..p.....T
TT.....TTTTTT........T
TT...p.TTTTTT..p.....T
TT.....TTTTTT........T
TT...p.TTTTTT..p.....T
TT.....TTTTTT........T
TT,,...........,,,..TT
TTT,,,,.......,,,,TTTT
TTTTTTTTTTTTTTTTTTTTTT
TTTTTTTTTTTTTTTTTTTTTT
"""

# ---- Forgotten Shrine (F035f): south of Route 112 (joined with offset 12: its gap at Route 112's
# x 20-21 is this map's x 8-9). Three tablets and an altar (objects) by a rock wall, a pond to the
# west, a lone tree to the east (13,7)-(14,8) and a large rock (an object) to the south.
FORGOTTEN = """
TTTTTTTT..TTTTTTTTTT
TTTTTTTT..TTTTTTTTTT
TTTTTT......TTTTTTTT
TTT............TTTTT
TT..............TTTT
T~~~~............TTT
T~~~~.............TT
T~~~~.............TT
T____.............TT
TT,,..............TT
TT,,,.............TT
TTT,,,,........,,TTT
TTTTTTTTTTTTTTTTTTTT
TTTTTTTTTTTTTTTTTTTT
"""


def lone_tree(blocks, w, x, y):
    for dx in range(2):
        for dy in range(2):
            blocks[(y + dy) * w + x + dx] = blk(TREE[(dx, dy)], 1)


def main():
    w, h, b = build(HOLLOW)
    assert (w, h) == (24, 20)
    write_layout("AscensionWoodland", w, h, b)

    w, h, b = build(WHISPER)
    write_layout("AscensionWhisperingGrove", w, h, b)
    print("WhisperingGrove", w, h)

    w, h, b = build(TWIN)
    write_layout("AscensionTwinShrine", w, h, b)
    print("TwinShrine", w, h)

    w, h, b = build(FORGOTTEN)
    lone_tree(b, w, 13, 7)   # the lone tree, (13,7)-(14,8)
    write_layout("AscensionForgottenShrine", w, h, b)
    print("ForgottenShrine", w, h)

    # Sleeping Vault: Altering Cave's layout. The boss room is the raised east room; its north
    # wall at (27,8) is where Iron Valiant cuts the passage (map scripts set the metatiles).
    l, p, src = read_layout("LAYOUT_ALTERING_CAVE")
    write_layout("AscensionSleepingVault", l["width"], l["height"], src,
                 list(struct.unpack("<4H", open(os.path.join(ROOT, l["border_filepath"]), "rb").read())))
    # Stillwater Hollow: Marine Cave End's pool chamber.
    l, p, src = read_layout("LAYOUT_MARINE_CAVE_END")
    write_layout("AscensionStillwaterHollow", l["width"], l["height"], src,
                 list(struct.unpack("<4H", open(os.path.join(ROOT, l["border_filepath"]), "rb").read())))

    # Route 112: a gap through the fence and trees south of the path, to the Forgotten Shrine.
    edits = {}
    for x in (20, 21):
        for y in range(53, 60):
            edits[(x, y)] = blk(GRASS)
    set_blocks("LAYOUT_ROUTE112", edits)


if __name__ == "__main__":
    main()
