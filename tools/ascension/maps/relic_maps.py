#!/usr/bin/env python3
"""Pokémon Ascension F035b–g (D077): build the Echoes of the Forgotten map layouts.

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
# Owner playtest (a049): trees at a clearing's edge use Emerald's edge metatiles, chosen from the
# neighbours as the vanilla maps do (derived from every General-tileset map): a rounded crown where
# the tree meets open ground, the trunk's shadow on the grass below, and the crown of a tree drawn
# over the grass (or tall grass) cell above it.
QUAD = {(0, 0): "TL", (1, 0): "TR", (0, 1): "BL", (1, 1): "BR"}
CROWN_ON_GRASS = {"TL": 0x1CE, "TR": 0x1CF}
CROWN_ON_TALL = {"TL": 0x1C6, "TR": 0x1C7}
POND = dict(tl=0xB0, t=0xB1, tr=0xB2, l=0xB8, w=0xA1, r=0xBA, b=0x002)
SAND = 0x124        # Dewford secondary sand
DIRT = 0x121        # General: sandy ground (the Twin Shrine platforms)


def blk(m, coll=0, elev=3):
    return m | (coll << 10) | (elev << 12)


def whole_trees(rows, w, h):
    """A tree is 2x2: a plan's tree cell whose 2x2 block is only partly trees becomes grass, so no
    half-trees are drawn (owner playtest a049: trees were cut off)."""
    rows = [list(r) for r in rows]
    for by in range(0, h, 2):
        for bx in range(0, w, 2):
            cells = [(bx + dx, by + dy) for dx in range(2) for dy in range(2) if bx + dx < w and by + dy < h]
            trees = [c for c in cells if rows[c[1]][c[0]] == "T"]
            if trees and len(trees) < 4:
                for x, y in trees:
                    rows[y][x] = "."
    return ["".join(r) for r in rows]


def tree_edges(blocks, quad, w, h):
    """Emerald's edge metatiles for the trees (see QUAD), given each cell's tree quadrant or None."""
    def tree(x, y):
        return not (0 <= x < w and 0 <= y < h) or quad[y * w + x] is not None
    for y in range(h):
        for x in range(w):
            q = quad[y * w + x]
            if q is None:
                continue
            up, down, left, right = tree(x, y - 1), tree(x, y + 1), tree(x - 1, y), tree(x + 1, y)
            if q == "TL":
                m = 0x1D6 if not up and not left else 0x1D4
            elif q == "TR":
                m = 0x1D7 if not up and not right else 0x1D5
            elif q == "BL":
                m = 0x1DC if down else (0x1E6 if not left else 0x1E4)
            else:
                m = 0x1DD if down else (0x1E7 if not right else 0x1E5)
            blocks[y * w + x] = blk(m, 1)
            if q in ("TL", "TR") and y > 0 and quad[(y - 1) * w + x] is None:
                above = blocks[(y - 1) * w + x] & 0x3FF
                if above == GRASS:
                    blocks[(y - 1) * w + x] = blk(CROWN_ON_GRASS[q])
                elif above == TALL:
                    blocks[(y - 1) * w + x] = blk(CROWN_ON_TALL[q])


def build(plan):
    rows = [r for r in plan.strip("\n").split("\n")]
    h, w = len(rows), max(len(r) for r in rows)
    rows = whole_trees([r.ljust(w, "T") for r in rows], w, h)
    out = [0] * (w * h)
    quad = [None] * (w * h)
    for y in range(h):
        for x in range(w):
            c = rows[y][x]
            if c == "T":
                v = blk(TREE[(x % 2, y % 2)], 1)
                quad[y * w + x] = QUAD[(x % 2, y % 2)]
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
    return w, h, out, quad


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


def lone_tree(blocks, quad, w, x, y):
    for dx in range(2):
        for dy in range(2):
            blocks[(y + dy) * w + x + dx] = blk(TREE[(dx, dy)], 1)
            quad[(y + dy) * w + x + dx] = QUAD[(dx, dy)]


def main():
    w, h, b, q = build(HOLLOW)
    assert (w, h) == (24, 20)
    tree_edges(b, q, w, h)
    write_layout("AscensionWoodland", w, h, b)

    w, h, b, q = build(WHISPER)
    tree_edges(b, q, w, h)
    write_layout("AscensionWhisperingGrove", w, h, b)
    print("WhisperingGrove", w, h)

    w, h, b, q = build(TWIN)
    tree_edges(b, q, w, h)
    write_layout("AscensionTwinShrine", w, h, b)
    print("TwinShrine", w, h)

    w, h, b, q = build(FORGOTTEN)
    lone_tree(b, q, w, 13, 7)   # the lone tree, (13,7)-(14,8)
    tree_edges(b, q, w, h)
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
