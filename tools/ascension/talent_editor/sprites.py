"""The game's PNGs for the editor (F048): icons recoloured with their icon palette, colour 0 transparent.

Pure standard library: the PNG's palette chunk is swapped and a transparency chunk added; pixels
are not decoded. Results are cached in memory.
"""
import functools
import os
import struct
import zlib

from gamedata import tt

ICON_PALS = os.path.join(tt.ROOT, "graphics/pokemon/icon_palettes")


def read_jasc(path):
    lines = open(path).read().split()
    n = int(lines[2])
    nums = [int(x) for x in lines[3:3 + 3 * n]]
    return bytes(nums)


def chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)


def recolour(path, palette=None):
    d = open(path, "rb").read()
    if d[:8] != b"\x89PNG\r\n\x1a\n":
        return None
    out, i = [d[:8]], 8
    while i < len(d):
        n, kind = struct.unpack(">I4s", d[i:i + 8])
        body = d[i + 8:i + 8 + n]
        i += 12 + n
        if kind == b"PLTE":
            if palette:
                body = (palette + body[len(palette):])[:max(len(body), len(palette))]
            out.append(chunk(b"PLTE", body))
            out.append(chunk(b"tRNS", b"\x00"))   # colour 0 is the background
            continue
        if kind == b"tRNS":
            continue
        out.append(d[i - 12 - n:i])
    return b"".join(out)


@functools.lru_cache(maxsize=4096)
def _sprite(path, pal):
    if not path or not os.path.exists(path):
        return None
    palette = read_jasc(os.path.join(ICON_PALS, f"pal{pal}.pal")) if pal is not None else None
    return recolour(path, palette)


def sprite(game, kind, name):
    if kind == "type":
        return _sprite(os.path.join(tt.ROOT, "graphics/types", name.lower() + ".png"), None)
    info = game.species_info.get(name)
    if info is None:
        return None
    if kind == "icon" and info.get("icon"):
        return _sprite(os.path.join(tt.ROOT, info["icon"]), info.get("icon_pal", 0))
    if kind == "front" and info.get("front"):
        return _sprite(os.path.join(tt.ROOT, info["front"]), None)
    return None
