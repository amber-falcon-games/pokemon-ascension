#!/usr/bin/env python3
"""Find a reachable, free floor tile for a new item ball in a map (Pokémon Ascension F039d).

Usage: python3 -I tools/ascension/maps/find_item_spot.py MAP [MAP ...]   (run from the repo root)

For each map it flood-fills from the warps (and, for maps with connections, from the map edges)
over passable tiles, following the game's elevation rule; water (Surf, Waterfall) is crossed, as
the player can by then, and joins any shore. It then lists the
free land tiles (not water, not a ledge or door, not drawn under a roof or tree top; no object,
warp, sign or trigger on them), best
first: next to an existing item ball, then the farthest from the entrances (a dead end rewards
exploring). It is a helper, not a proof: field-move gates, ledges and puzzles are not modelled, so
check each chosen spot in the game.
"""
import json
import re
import struct
import sys
from collections import deque

PRIMARY_COUNT = 512
# Floor behaviours an item ball can sit on (include/constants/metatile_behaviors.h order).
FLOOR = {0x00, 0x02, 0x03, 0x06, 0x07, 0x08, 0x0B, 0x0C, 0x21, 0x24, 0x25}
WATER = set(range(0x10, 0x1B)) | {0x23, 0x2B}


def tileset_attrs(name):
    src = open("src/data/tilesets/metatiles.h").read()
    m = re.search(r"gMetatileAttributes_%s\[\] = INCBIN_U16\(\"([^\"]+)\"\)" % re.escape(name[len("gTileset_"):]), src)
    if not m:
        return []
    data = open(m.group(1), "rb").read()
    return list(struct.unpack("<%dH" % (len(data) // 2), data))


def load(map_name):
    m = json.load(open(f"data/maps/{map_name}/map.json"))
    layouts = json.load(open("data/layouts/layouts.json"))["layouts"]
    lay = next(l for l in layouts if l.get("id") == m["layout"])
    w, h = lay["width"], lay["height"]
    raw = open(lay["blockdata_filepath"], "rb").read()
    blocks = struct.unpack("<%dH" % (w * h), raw[: w * h * 2])
    prim = tileset_attrs(lay["primary_tileset"])
    sec = tileset_attrs(lay["secondary_tileset"])

    def behavior(b):
        mid = b & 0x3FF
        attrs = prim if mid < PRIMARY_COUNT else sec
        idx = mid if mid < PRIMARY_COUNT else mid - PRIMARY_COUNT
        if idx >= len(attrs):
            return 0xFF
        if attrs[idx] >> 12:   # a covered or split layer: drawn under a roof or a tree top
            return 0xFE
        return attrs[idx] & 0xFF

    grid = {}
    for y in range(h):
        for x in range(w):
            b = blocks[y * w + x]
            grid[(x, y)] = ((b >> 10) & 3, b >> 12, behavior(b))
    return m, w, h, grid


def spots(map_name, count=5):
    m, w, h, grid = load(map_name)
    taken = set()
    for key in ("object_events", "warp_events", "coord_events", "bg_events"):
        for e in m.get(key) or []:
            taken.add((e["x"], e["y"]))
    balls = [(o["x"], o["y"]) for o in m["object_events"] if o.get("graphics_id") == "OBJ_EVENT_GFX_ITEM_BALL"]
    starts = [(e["x"], e["y"]) for e in m.get("warp_events") or []]
    edges = {"up": lambda x, y: y == 0, "down": lambda x, y: y == h - 1,
             "left": lambda x, y: x == 0, "right": lambda x, y: x == w - 1}
    for c in m.get("connections") or []:
        on_edge = edges.get(c["direction"])
        if on_edge:
            starts += [(x, y) for (x, y) in grid if on_edge(x, y)]
    dist, queue = {}, deque()
    for s in starts:
        if s in grid:
            z = grid[s][1]
            dist[(s, z)] = 0
            queue.append((s, z))
    while queue:
        (x, y), z = queue.popleft()
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            n = (x + dx, y + dy)
            if n not in grid:
                continue
            col, elev, beh = grid[n]
            if col:
                continue
            here_water = grid[(x, y)][2] in WATER
            if not (beh in WATER or here_water) and elev not in (0, 15) and z not in (0, 15) and elev != z:
                continue
            nz = z if elev in (0, 15) else elev
            if (n, nz) not in dist:
                dist[(n, nz)] = dist[((x, y), z)] + 1
                queue.append((n, nz))
    best = {}
    for (p, z), d in dist.items():
        col, elev, beh = grid[p]
        if p in taken or beh not in FLOOR or beh in WATER or elev in (0, 1, 15):
            continue
        best[p] = max(best.get(p, 0), d), elev
    def score(item):
        (x, y), (d, _) = item
        near = min((abs(x - bx) + abs(y - by) for bx, by in balls), default=99)
        return (0 if near == 1 else 1, -d)
    return sorted(best.items(), key=score)[:count], balls


if __name__ == "__main__":
    for name in sys.argv[1:]:
        found, balls = spots(name)
        print(name, "balls:", balls)
        for (x, y), (d, elev) in found:
            print(f"  ({x},{y}) elevation {elev}, {d} steps from an entrance")
