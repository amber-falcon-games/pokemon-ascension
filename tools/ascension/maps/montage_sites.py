#!/usr/bin/env python3
"""Pokémon Ascension D082: build the two montage altar sites' layouts from Emerald layouts.

  AscensionMagmaDig     a copy of Fiery Path (inland, volcanic rock); the altar stands in the
                        recess at the back of the dead-end chamber at the top left (8,2).
  AscensionAquaSeaCave  a copy of Shoal Cave's high-tide entrance room (sand, rock, sea water);
                        its top-left cave mouth is walled up, so the sand cove there is the back of
                        the cave, and the altar stands against that wall (6,3).

Idempotent: run again after editing. Own layouts, so the sites can later become dungeons.
  python3 tools/ascension/maps/montage_sites.py   (from anywhere)
"""
import os
import shutil
import struct

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
WALL = 0x619   # Cave tileset: plain rock wall (collision 1), as around the cave mouth

SITES = {
    "AscensionMagmaDig": ("FieryPath", 35, {}),
    "AscensionAquaSeaCave": ("ShoalCave_HighTideEntranceRoom", 35,
                             {(x, y): WALL | (1 << 10) for x in (5, 6, 7) for y in (1, 2)}),
}

for name, (src, width, edits) in SITES.items():
    d = os.path.join(ROOT, "data/layouts", name)
    os.makedirs(d, exist_ok=True)
    shutil.copy(os.path.join(ROOT, "data/layouts", src, "border.bin"), d)
    raw = open(os.path.join(ROOT, "data/layouts", src, "map.bin"), "rb").read()
    blocks = list(struct.unpack("<%dH" % (len(raw) // 2), raw))
    for (x, y), b in edits.items():
        blocks[y * width + x] = b
    open(os.path.join(d, "map.bin"), "wb").write(struct.pack("<%dH" % len(blocks), *blocks))
    print(name, "from", src, len(edits), "edits")
