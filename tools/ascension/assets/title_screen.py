#!/usr/bin/env python3
"""Build the Ascension title screen background (A19, D083).

Layers, back to front (see src/title_screen.c):
  BG0  scene     the rift over the sea, 240x160, palette rows 10-13 and 15
  OBJ  clouds    a 256x96 strip of 64x32 sprites, scrolled sideways
  BG1  dragon    Mega Rayquaza's silhouette, palette row 14, faded in and bobbing
  BG2  logo      the POKeMON logo (unchanged art; palette compacted to rows 0-9)
  OBJ  banner    "ASCENSION" (tools/ascension/assets/title_banner.py)

The dragon is drawn from the game's own Mega Rayquaza front sprite: flipped,
reduced to three dark body tones, scaled with Scale3x, rim-lit from the rift
and given a two-step halo.

Sources live in graphics/title_screen/source/:
  scene.png    240x160 RGB master (import with --import-scene)
  clouds.png   256x96 RGBA master (import with --import-clouds; magenta keyed)

Outputs in graphics/title_screen/:
  ascension_bg.png      shared 4bpp tile sheet for BG0 and BG1 (char base 1)
  ascension_scene.bin   BG0 tilemap (32x32)
  ascension_dragon.bin  BG1 tilemap (32x32)
  ascension_bg.pal      palette rows 10-15 (96 colours)
  ascension_clouds.png  4bpp sprite sheet with its own 16-colour palette
  pokemon_logo.png/.pal indices compacted so the logo uses rows 0-9 only

Usage:
  title_screen.py [--import-scene IMG] [--import-clouds IMG] [--preview PNG]
"""
import argparse
import os
import numpy as np
from PIL import Image, ImageFilter

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", "..", ".."))
GFX = os.path.join(ROOT, "graphics", "title_screen")
SRC = os.path.join(GFX, "source")
MEGA = os.path.join(ROOT, "graphics", "pokemon", "rayquaza", "mega", "front.png")

SCENE_ROWS = [10, 11, 12, 13, 15]
DRAGON_ROW = 14
FIRST_ROW = 10
MAX_TILES = 1024          # 4bpp tile index limit from one char base
SCREEN_W, SCREEN_H = 240, 160
DRAGON_X = 120            # silhouette centre, screen pixels
DRAGON_TOP = -28          # silhouette top (runs off the top of the screen)
CLOUD_Y = 56              # cloud strip top on screen (also in title_screen.c)

# Dragon palette row 14: 0 transparent, 1-3 body, 4-5 rim, 6-7 halo.
DRAGON_PAL = [(0, 0, 0), (12, 16, 40), (20, 26, 58), (26, 52, 88),
              (70, 170, 205), (150, 236, 248), (43, 90, 137), (25, 48, 97)]


def to15(rgb):
    return tuple((c >> 3) << 3 for c in rgb)


# ---------------------------------------------------------------- dragon

def scale3x(a):
    h, w = a.shape
    o = np.zeros((h * 3, w * 3), a.dtype)
    p = np.pad(a, 1, mode="edge")
    for y in range(h):
        for x in range(w):
            A, B, C = p[y, x], p[y, x + 1], p[y, x + 2]
            D, E, F = p[y + 1, x], p[y + 1, x + 1], p[y + 1, x + 2]
            G, H, I = p[y + 2, x], p[y + 2, x + 1], p[y + 2, x + 2]
            e = [E] * 9
            if D == B and D != H and B != F: e[0] = D
            if (D == B and D != H and B != F and E != C) or (B == F and B != D and F != H and E != A): e[1] = B
            if B == F and B != D and F != H: e[2] = F
            if (H == D and H != F and D != B and E != A) or (D == B and D != H and B != F and E != G): e[3] = D
            if (B == F and B != D and F != H and E != I) or (F == H and F != B and H != D and E != C): e[5] = F
            if H == D and H != F and D != B: e[6] = D
            if (F == H and F != B and H != D and E != G) or (H == D and H != F and D != B and E != I): e[7] = H
            if F == H and F != B and H != D: e[8] = F
            for k in range(9):
                o[3 * y + k // 3, 3 * x + k % 3] = e[k]
    return o


def build_dragon():
    """Return a SCREEN-sized array of dragon palette indices (0 = clear)."""
    sp = Image.open(MEGA)
    idx = np.array(sp)[:, ::-1]
    pal = np.array(sp.getpalette()[:48]).reshape(16, 3)
    cls = np.zeros(16, int)
    for i in range(1, 16):
        r, g, b = pal[i]
        lum = (int(r) + g + b) / 3
        if (r > 150 and g > 100 and b < 120) or (r > 150 and g < 100):
            cls[i] = 3          # markings
        else:
            cls[i] = 1 if lum < 85 else 2
    c = scale3x(cls[idx])
    h, w = c.shape
    out = c.copy()
    for y in range(h):
        for x in range(w):
            if not c[y, x]:
                continue
            empty = []
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                X, Y = x + dx, y + dy
                if not (0 <= X < w and 0 <= Y < h) or c[Y, X] == 0:
                    empty.append((X, Y))
            if empty:
                out[y, x] = 5 if any(Y < y or X > x for X, Y in empty) else 4
    pad = 8
    body = Image.fromarray(((c > 0) * 255).astype(np.uint8))
    big = Image.new("L", (w + 2 * pad, h + 2 * pad), 0)
    big.paste(body, (pad, pad))
    d1 = np.array(big.filter(ImageFilter.MaxFilter(5))) > 0
    d2 = np.array(big.filter(ImageFilter.MaxFilter(9))) > 0
    full = np.zeros((h + 2 * pad, w + 2 * pad), np.uint8)
    full[d2] = 7
    full[d1] = 6
    inner = out > 0
    full[pad:pad + h, pad:pad + w][inner] = out[inner]
    # Place on a 256x256 canvas in screen coordinates (BG1 scrolls 0,0).
    # Rows above the screen wrap to the bottom of the map, so the bob
    # (a small negative BG1VOFS) still shows the body running off the top.
    canvas = np.zeros((256, 256), np.uint8)
    fh, fw = full.shape
    x0 = DRAGON_X - fw // 2
    y0 = DRAGON_TOP
    assert y0 + fh <= 256 + y0, "dragon taller than the map"
    for y in range(fh):
        sy = (y0 + y) % 256
        for x in range(fw):
            sx = x0 + x
            if 0 <= sx < 256 and full[y, x]:
                canvas[sy, sx] = full[y, x]
    return canvas


# ---------------------------------------------------------------- scene

def kmeans(data, k, iters=12, seed=1):
    rng = np.random.default_rng(seed)
    data = np.asarray(data, float)
    if len(np.unique(data, axis=0)) <= k:
        u = np.unique(data, axis=0)
        return u
    # k-means++ init
    cent = [data[rng.integers(len(data))]]
    for _ in range(1, k):
        d = np.min(((data[:, None, :] - np.array(cent)[None]) ** 2).sum(-1), axis=1)
        cent.append(data[rng.choice(len(data), p=d / d.sum())])
    cent = np.array(cent)
    for _ in range(iters):
        lab = np.argmin(((data[:, None, :] - cent[None]) ** 2).sum(-1), axis=1)
        for j in range(k):
            m = data[lab == j]
            if len(m):
                cent[j] = m.mean(0)
    return cent


def quantise_scene(rgb):
    """Tile-based palette quantisation: 600 tiles into 5 palettes of 15."""
    th, tw = SCREEN_H // 8, SCREEN_W // 8
    tiles = rgb.reshape(th, 8, tw, 8, 3).swapaxes(1, 2).reshape(th * tw, 64, 3).astype(float)
    npal = len(SCENE_ROWS)
    # Group tiles by their mean colour and spread, then refine by error.
    feat = np.concatenate([tiles.mean(1), tiles.std(1)], 1)
    group = np.argmin(((feat[:, None] - kmeans(feat, npal)[None]) ** 2).sum(-1), 1)
    pals = None
    for _ in range(4):
        pals = []
        for g in range(npal):
            px = tiles[group == g].reshape(-1, 3)
            if len(px) == 0:
                px = tiles.reshape(-1, 3)
            sample = px[np.random.default_rng(g).choice(len(px), min(len(px), 6000), replace=False)]
            c = kmeans(sample, 15)
            c = np.array([to15(tuple(int(round(v)) for v in col)) for col in c], float)
            if len(c) < 15:
                c = np.concatenate([c, np.repeat(c[:1], 15 - len(c), 0)])
            pals.append(c)
        pals = np.array(pals)
        err = np.zeros((len(tiles), npal))
        for g in range(npal):
            d = ((tiles[:, :, None, :] - pals[g][None, None]) ** 2).sum(-1)
            err[:, g] = d.min(-1).sum(-1)
        group = np.argmin(err, 1)
    idx = np.zeros((len(tiles), 64), np.uint8)
    for t in range(len(tiles)):
        d = ((tiles[t][:, None, :] - pals[group[t]][None]) ** 2).sum(-1)
        idx[t] = np.argmin(d, 1) + 1
    return idx, group, pals


# ---------------------------------------------------------------- clouds

def build_clouds(img):
    """Recolour the cloud strip to the scene's blues and quantise to 15."""
    a = np.array(img.convert("RGBA")).astype(float)
    alpha = a[..., 3] > 127
    lum = (a[..., 0] * 0.3 + a[..., 1] * 0.59 + a[..., 2] * 0.11) / 255.0
    dark = np.array([18, 30, 70], float)
    light = np.array([150, 190, 230], float)
    col = dark[None, None] + (light - dark)[None, None] * lum[..., None]
    px = col[alpha]
    pal = kmeans(px[np.random.default_rng(3).choice(len(px), min(len(px), 8000), replace=False)], 15)
    pal = np.array([to15(tuple(int(round(v)) for v in c)) for c in pal], float)
    order = np.argsort(pal.sum(1))
    pal = pal[order]
    h, w = alpha.shape
    out = np.zeros((h, w), np.uint8)
    d = ((col[:, :, None, :] - pal[None, None]) ** 2).sum(-1)
    out[alpha] = (np.argmin(d, -1) + 1)[alpha]
    return out, pal


# ---------------------------------------------------------------- logo

def compact_logo():
    path = os.path.join(GFX, "pokemon_logo.png")
    im = Image.open(path)
    used = sorted(set(im.get_flattened_data()))
    if used[0] != 0:
        used = [0] + used
    remap = {old: new for new, old in enumerate(used)}
    assert len(used) <= FIRST_ROW * 16, f"logo uses {len(used)} colours"
    pal = im.getpalette()
    newpal = []
    for new in range(256):
        if new < len(used):
            newpal += pal[used[new] * 3:used[new] * 3 + 3]
        else:
            newpal += [0, 0, 0]
    out = Image.new("P", im.size)
    out.putdata([remap[v] for v in im.get_flattened_data()])
    out.putpalette(newpal)
    out.save(path)
    with open(os.path.join(GFX, "pokemon_logo.pal"), "w", newline="\r\n") as f:
        f.write("JASC-PAL\n0100\n256\n")
        for i in range(256):
            f.write("%d %d %d\n" % tuple(newpal[i * 3:i * 3 + 3]))
    return len(used)


# ---------------------------------------------------------------- output

def write_pal(path, colours):
    with open(path, "w", newline="\r\n") as f:
        f.write("JASC-PAL\n0100\n%d\n" % len(colours))
        for c in colours:
            f.write("%d %d %d\n" % tuple(int(v) for v in c))


def tile_key(t):
    return t.tobytes()


def flips(t):
    yield t, 0
    yield t[:, ::-1], 1
    yield t[::-1, :], 2
    yield t[::-1, ::-1], 3


def add_tiles(tileset, lookup, grid, rows_of):
    """grid: (32,32,8,8) indices; rows_of: (32,32) palette row. Returns map."""
    m = np.zeros((32, 32), np.uint16)
    for ty in range(32):
        for tx in range(32):
            t = grid[ty, tx]
            if not t.any():
                entry = 0
            else:
                entry = None
                for ft, fl in flips(t):
                    k = tile_key(ft)
                    if k in lookup:
                        entry = lookup[k] | ((fl & 1) << 10) | ((fl >> 1) << 11)
                        break
                if entry is None:
                    lookup[tile_key(t)] = len(tileset)
                    entry = len(tileset)
                    tileset.append(t.copy())
            m[ty, tx] = entry | (rows_of[ty, tx] << 12)
    return m


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--import-scene")
    ap.add_argument("--import-clouds")
    ap.add_argument("--preview")
    a = ap.parse_args()
    os.makedirs(SRC, exist_ok=True)
    if a.import_scene:
        Image.open(a.import_scene).convert("RGB").resize((SCREEN_W, SCREEN_H), Image.BOX).save(os.path.join(SRC, "scene.png"))
    if a.import_clouds:
        cl = Image.open(a.import_clouds).convert("RGB")
        c = np.array(cl).astype(int)
        magenta = ((c[..., 0] - c[..., 1]) > 40) & ((c[..., 2] - c[..., 1]) > 40)
        keep = ~magenta & (c[..., 0] < c[..., 2] - 10)
        mask = Image.fromarray((keep * 255).astype(np.uint8)).resize((256, 85), Image.BOX)
        mask = mask.point(lambda v: 255 if v > 200 else 0)
        rgba = cl.resize((256, 85), Image.BOX).convert("RGBA")
        rgba.putalpha(mask)
        strip = Image.new("RGBA", (256, 96), (0, 0, 0, 0))
        strip.paste(rgba, (0, 0))
        strip.save(os.path.join(SRC, "clouds.png"))

    logo_colours = compact_logo()

    # Scene
    scene = np.array(Image.open(os.path.join(SRC, "scene.png")).convert("RGB"))
    sidx, sgroup, spals = quantise_scene(scene)
    th, tw = SCREEN_H // 8, SCREEN_W // 8
    sgrid = np.zeros((32, 32, 8, 8), np.uint8)
    srows = np.zeros((32, 32), np.uint16)
    for t in range(th * tw):
        ty, tx = divmod(t, tw)
        sgrid[ty, tx] = sidx[t].reshape(8, 8)
        srows[ty, tx] = SCENE_ROWS[sgroup[t]]

    # Dragon
    dragon = build_dragon()
    dgrid = dragon.reshape(32, 8, 32, 8).swapaxes(1, 2)
    drows = np.full((32, 32), DRAGON_ROW, np.uint16)

    tileset = [np.zeros((8, 8), np.uint8)]   # tile 0 stays blank
    lookup = {tile_key(tileset[0]): 0}
    smap = add_tiles(tileset, lookup, sgrid, srows)
    dmap = add_tiles(tileset, lookup, dgrid, drows)
    assert len(tileset) <= MAX_TILES, f"{len(tileset)} tiles"

    n = len(tileset)
    rows = (n + 31) // 32
    sheet = np.zeros((rows * 8, 256), np.uint8)
    for i, t in enumerate(tileset):
        ty, tx = divmod(i, 32)
        sheet[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8] = t
    img = Image.fromarray(sheet, "P")
    grey = []
    for i in range(16):
        grey += [i * 17] * 3
    img.putpalette(grey)
    img.save(os.path.join(GFX, "ascension_bg.png"))
    smap.astype("<u2").tofile(os.path.join(GFX, "ascension_scene.bin"))
    dmap.astype("<u2").tofile(os.path.join(GFX, "ascension_dragon.bin"))

    rows_pal = []
    for r in range(FIRST_ROW, 16):
        if r == DRAGON_ROW:
            row = [to15(c) for c in DRAGON_PAL] + [(0, 0, 0)] * 8
        elif r in SCENE_ROWS:
            row = [(0, 0, 0)] + [tuple(int(v) for v in c) for c in spals[SCENE_ROWS.index(r)]]
        else:
            row = [(0, 0, 0)] * 16
        rows_pal += row
    write_pal(os.path.join(GFX, "ascension_bg.pal"), rows_pal)

    # Clouds
    cidx, cpal = build_clouds(Image.open(os.path.join(SRC, "clouds.png")))
    cim = Image.fromarray(cidx, "P")
    cp = [255, 0, 255] + [int(v) for c in cpal for v in c]
    cp += [0] * (48 - len(cp))
    cim.putpalette(cp)
    cim.save(os.path.join(GFX, "ascension_clouds.png"))

    print(f"logo colours {logo_colours}, tiles {n} ({n * 32} bytes), sheet rows {rows}")

    if a.preview:
        preview(a.preview, rows_pal, smap, dmap, tileset, cidx, cpal)


def render_bg(m, tileset, pal):
    out = np.zeros((256, 256, 4), np.uint8)
    for ty in range(32):
        for tx in range(32):
            e = int(m[ty, tx])
            t = tileset[e & 0x3FF]
            if e & 0x400:
                t = t[:, ::-1]
            if e & 0x800:
                t = t[::-1, :]
            row = e >> 12
            for y in range(8):
                for x in range(8):
                    v = t[y, x]
                    if v:
                        out[ty * 8 + y, tx * 8 + x] = (*pal[(row - FIRST_ROW) * 16 + v], 255)
    return Image.fromarray(out, "RGBA")


def preview(path, rows_pal, smap, dmap, tileset, cidx, cpal):
    bg = render_bg(smap, tileset, rows_pal).crop((0, 0, SCREEN_W, SCREEN_H))
    dr = render_bg(dmap, tileset, rows_pal).crop((0, 0, SCREEN_W, SCREEN_H))
    cl = np.zeros(cidx.shape + (4,), np.uint8)
    for i, c in enumerate(cpal):
        cl[cidx == i + 1] = (*[int(v) for v in c], 255)
    cl = Image.fromarray(cl, "RGBA")
    f = bg.copy()
    f.alpha_composite(cl.crop((0, 0, SCREEN_W, cl.height)), (0, CLOUD_Y))
    f.alpha_composite(dr)
    f.convert("RGB").resize((SCREEN_W * 3, SCREEN_H * 3), Image.NEAREST).save(path)


if __name__ == "__main__":
    main()
