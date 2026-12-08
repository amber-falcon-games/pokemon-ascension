#!/usr/bin/env python3
"""Print or edit a layout's metatile ids (F035 map tooling).
  mapgrid.py LAYOUT x0 y0 x1 y1            print metatile ids (hex) and collision (* = blocked)
  mapgrid.py LAYOUT set x y METATILE [COLL] set one block (METATILE hex, COLL 0/1)
"""
import json, os, struct, sys
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))

def load(lid):
    for l in json.load(open(os.path.join(ROOT, "data/layouts/layouts.json")))["layouts"]:
        if l.get("id") == lid:
            p = os.path.join(ROOT, l["blockdata_filepath"])
            d = open(p, "rb").read()
            return l, p, list(struct.unpack("<%dH" % (len(d) // 2), d))
    raise KeyError(lid)

def save(p, b):
    open(p, "wb").write(struct.pack("<%dH" % len(b), *b))

if __name__ == "__main__":
    a = sys.argv[1:]
    l, p, b = load(a[0]); w = l["width"]
    if a[1] == "set":
        x, y, m = int(a[2]), int(a[3]), int(a[4], 16)
        c = int(a[5]) if len(a) > 5 else (b[y * w + x] >> 10) & 3
        b[y * w + x] = (b[y * w + x] & 0xF000) | (c << 10) | m
        save(p, b)
    else:
        x0, y0, x1, y1 = map(int, a[1:5])
        print("     " + " ".join("%4d " % x for x in range(x0, x1 + 1)))
        for y in range(y0, y1 + 1):
            print("%4d " % y + " ".join("%3X%s%X" % (b[y*w+x] & 0x3FF, "*" if (b[y*w+x] >> 10) & 3 else " ", b[y*w+x] >> 12) for x in range(x0, x1 + 1)))
