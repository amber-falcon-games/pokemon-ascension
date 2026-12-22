"""Convert the owner's F044 art (asset a056) into the game's graphics: Mega Rapidash, Solarush, Rapidashite.

Sources (the owner's ChatGPT images, flat magenta background; the item icon on a transparent one):
  graphics/pokemon/rapidash/mega/source/sheet.png      front idle, front rearing, back, two small icon poses
  graphics/pokemon/rapidash/mega/source/icon.png       the party icon, two frames (owner, F063)
  graphics/pokemon/solarush/source/icon.png            Solarush's party icon, two frames (owner)
  graphics/pokemon/rapidash/mega/source/back.png       the back sprite, framed like Rapidash's (owner, F063)
  graphics/pokemon/rapidash/mega/source/overworld.png  overworld: down A/B, up A/B, left A/B
  graphics/pokemon/solarush/source/sheet.png           front idle, front gallop, (back, unused), then
                                                       overworld down A/B, up A/B, left A/B
  graphics/pokemon/solarush/source/back.png            the back sprite (owner: replaces the sheet's)
  graphics/items/source/rapidashite.png                the item icon
Outputs, as F042's omniyena_sprites.py: anim_front.png (64x128, two frames), back.png (64x64),
icon.png (32x64, two frames, shared icon palette), overworld.png (192x32: down, down step, up, up step,
left, left step), normal/shiny/overworld palettes; graphics/items/icons/rapidashite.png (24x24) and
graphics/items/icon_palettes/rapidashite.pal.

Each target pixel takes the most common palette colour of its source cell (the outline colour counts
double so thin outlines survive), then the silhouette edge is outlined. Palette: k-means over the
battle poses, GBA 5-bit, darkest first (index 1 is the outline); index 0 is transparent. Shiny
(provisional, D090): the fire's hue turns blue-violet; body, stripes, horn and outline stay.

Usage: python3 -I tools/ascension/assets/f044_sprites.py [--preview DIR]
"""
import argparse
import colorsys
import os
import numpy as np
from PIL import Image

ap = argparse.ArgumentParser()
ap.add_argument('--preview', help='write 4x previews of every output in this folder')
args = ap.parse_args()
rng = np.random.default_rng(1)
MAGENTA = np.array([255.0, 0, 255])


def load(path, drop_wisps=False):
    """drop_wisps: the light cyan electric arcs around Solarush shrink to thin squiggles at GBA size,
    so they count as background (its fire, horn and star stay)."""
    im = Image.open(path)
    A = np.array(im.convert('RGB')).astype(float)
    if im.mode == 'RGBA':
        bg = np.array(im)[:, :, 3] < 128
    else:
        R, G, B = A[..., 0], A[..., 1], A[..., 2]
        bg = ((R - G) > 50) & ((B - G) > 50)          # magenta and its anti-aliased fringe
    if drop_wisps:
        R, G, B = A[..., 0], A[..., 1], A[..., 2]
        bg |= (B > 150) & (B - R > 40) & (G > 120)
    return A, bg


def find_poses(bg, grow, cell=8, minw=40):
    """Poses = groups of art on a coarse grid (grown by `grow` cells so wisps join their body),
    each the box of its art, in reading order (rows of poses, then left to right)."""
    fg = ~bg
    H, W = fg.shape
    h, w = H // cell, W // cell
    g = fg[:h * cell, :w * cell].reshape(h, cell, w, cell).sum((1, 3)) > 2
    d = g.copy()
    for _ in range(grow):
        e = d.copy()
        e[1:] |= d[:-1]; e[:-1] |= d[1:]; e[:, 1:] |= d[:, :-1]; e[:, :-1] |= d[:, 1:]
        d = e
    seen = np.zeros((h, w), bool)
    boxes = []
    for y in range(h):
        for x in range(w):
            if not d[y, x] or seen[y, x]:
                continue
            stack, ys, xs = [(y, x)], [], []
            seen[y, x] = True
            while stack:
                cy, cx = stack.pop()
                if g[cy, cx]:
                    ys.append(cy); xs.append(cx)
                for ny, nx in ((cy + 1, cx), (cy - 1, cx), (cy, cx + 1), (cy, cx - 1)):
                    if 0 <= ny < h and 0 <= nx < w and d[ny, nx] and not seen[ny, nx]:
                        seen[ny, nx] = True
                        stack.append((ny, nx))
            if xs and (max(xs) + 1 - min(xs)) * cell >= minw:
                boxes.append([min(xs) * cell, min(ys) * cell, (max(xs) + 1) * cell, (max(ys) + 1) * cell])
    # Tighten each box to its art pixels, then sort into rows (a pose starting within the first
    # pose's height of a row's top is in that row).
    out = []
    for x0, y0, x1, y1 in boxes:
        sub = fg[y0:y1, x0:x1]
        ys, xs = np.nonzero(sub)
        out.append((x0 + xs.min(), y0 + ys.min(), x0 + xs.max() + 1, y0 + ys.max() + 1))
    out.sort(key=lambda b: b[1])
    rows = []
    for b in out:
        if rows and b[1] < rows[-1][0][3] - (rows[-1][0][3] - rows[-1][0][1]) // 3:
            rows[-1].append(b)
        else:
            rows.append([b])
    return [b for r in rows for b in sorted(r)]


def gba(c):
    return np.clip(np.round(np.asarray(c, float) / 8) * 8, 0, 248)


def build_palette(srcs, k=15):
    px = np.concatenate([A[y0:y1, x0:x1][~bg[y0:y1, x0:x1]] for (A, bg), (x0, y0, x1, y1) in srcs])
    samp = px[rng.choice(len(px), min(60000, len(px)), replace=False)]
    C = [samp[rng.integers(len(samp))]]
    for _ in range(k - 1):                          # k-means++ seeding
        dd = np.min(((samp[:, None, :] - np.array(C)[None]) ** 2).sum(-1), 1)
        C.append(samp[rng.choice(len(samp), p=dd / dd.sum())])
    C = np.array(C)
    for _ in range(40):
        lab = np.argmin(((samp[:, None, :] - C[None]) ** 2).sum(-1), 1)
        C = np.array([samp[lab == j].mean(0) if (lab == j).any() else C[j] for j in range(k)])
    cols = sorted((gba(c) for c in C), key=lambda c: c.sum())
    cols[0] = gba(np.minimum(cols[0], 40))          # a true dark outline
    return np.array(cols)


def labels(src, box, pal):
    A, bg = src
    x0, y0, x1, y1 = box
    lab = np.argmin(((A[y0:y1, x0:x1][:, :, None, :] - pal[None, None]) ** 2).sum(-1), 2)
    lab[bg[y0:y1, x0:x1]] = -1
    return lab


def downscale(lab, w, h):
    sh, sw = lab.shape
    out = np.full((h, w), -1)
    for ty in range(h):
        for tx in range(w):
            c = lab[ty * sh // h:max(ty * sh // h + 1, (ty + 1) * sh // h),
                    tx * sw // w:max(tx * sw // w + 1, (tx + 1) * sw // w)]
            if (c < 0).mean() > 0.5:
                continue
            counts = np.bincount(c[c >= 0], minlength=16).astype(float)
            counts[0] *= 2
            out[ty, tx] = counts.argmax()
    return out


def drop_specks(img, minpix=10):
    """Detached fragments smaller than minpix pixels (wisps and sparks that shrink to a few pixels)
    would become outlined specks: drop them."""
    h, w = img.shape
    seen = np.zeros((h, w), bool)
    out = img.copy()
    for y in range(h):
        for x in range(w):
            if img[y, x] < 0 or seen[y, x]:
                continue
            stack, comp = [(y, x)], []
            seen[y, x] = True
            while stack:
                cy, cx = stack.pop()
                comp.append((cy, cx))
                for ny in (cy - 1, cy, cy + 1):
                    for nx in (cx - 1, cx, cx + 1):
                        if 0 <= ny < h and 0 <= nx < w and img[ny, nx] >= 0 and not seen[ny, nx]:
                            seen[ny, nx] = True
                            stack.append((ny, nx))
            if len(comp) < minpix:
                for cy, cx in comp:
                    out[cy, cx] = -1
    return out


def outline(img, open_edges=()):
    """Opaque pixels on the silhouette edge become the outline (palette entry 0 of the 15). Frame
    edges named in open_edges ('bottom', 'left') are where the art is cut off: no outline there."""
    o = img.copy()
    h, w = img.shape
    for y in range(h):
        for x in range(w):
            if img[y, x] < 0:
                continue
            for dy, dx, edge in ((-1, 0, 'top'), (1, 0, 'bottom'), (0, -1, 'left'), (0, 1, 'right')):
                yy, xx = y + dy, x + dx
                if not (0 <= yy < h and 0 <= xx < w):
                    if edge not in open_edges:
                        o[y, x] = 0
                elif img[yy, xx] < 0:
                    o[y, x] = 0
    return o


def scale_for(boxes, maxw, maxh):
    return min(min(maxw / (b[2] - b[0]), maxh / (b[3] - b[1])) for b in boxes)


def fit(src, box, pal, s):
    x0, y0, x1, y1 = box
    w, h = max(1, round((x1 - x0) * s)), max(1, round((y1 - y0) * s))
    return outline(drop_specks(downscale(labels(src, box, pal), w, h), max(4, w * h // 200)))


def place(canvas, img, cx, bottom):
    h, w = img.shape
    x, y = cx - w // 2, bottom - h + 1
    region = canvas[y:y + h, x:x + w]
    region[img >= 0] = img[img >= 0] + 1            # palette index 0 is transparent


def save(path, idx, pal16):
    im = Image.fromarray(idx.astype(np.uint8), 'P')
    im.putpalette([int(v) for v in np.asarray(pal16).reshape(-1)] + [0] * (768 - 3 * len(pal16)))
    im.save(path)


def write_pal(path, pal16):
    with open(path, 'w', newline='\r\n') as f:
        f.write('JASC-PAL\n0100\n16\n')
        for c in pal16:
            f.write('%d %d %d\n' % tuple(int(v) for v in c))


def shiny(pal16):
    """Provisional (D090): fire colours (saturated reds to yellows) turn blue-violet."""
    out = pal16.copy()
    for i, c in enumerate(pal16[1:], 1):
        h, sv, v = colorsys.rgb_to_hsv(*(np.asarray(c) / 255))
        if sv > 0.55 and v > 0.45 and (h < 0.17 or h > 0.95):   # fire, not the ivory body or gold-grey
            out[i] = gba(np.array(colorsys.hsv_to_rgb((h + 0.62) % 1, sv, v)) * 255)
    return out


def icon_palette(n):
    lines = open('graphics/pokemon/icon_palettes/pal%d.pal' % n).read().split('\n')[3:19]
    return np.array([[int(v) for v in ln.split()] for ln in lines], float)


def to_icon(img, pal, ipal):
    out = np.zeros(img.shape, int)
    for (y, x), v in np.ndenumerate(img):
        if v > 0:
            c = pal[v - 1]
            out[y, x] = 1 + int(np.argmin(((ipal[1:] - c) ** 2).sum(1)))
    return out


def front_frames(src, a, b, pal, maxw=63, maxh=60):
    frames = np.zeros((128, 64), int)
    s = scale_for([a, b], maxw, maxh)
    fa, fb = fit(src, a, pal, s), fit(src, b, pal, s)
    place(frames[:64], fa, 32, 62)
    place(frames[64:], fb, 32, 62)
    return frames


def back_frame(src, box, pal, width=64):
    """An over-the-shoulder pose filling the frame's width, running off the bottom (and left)."""
    x0, y0, x1, y1 = box
    s = width / (x1 - x0)
    img = outline(drop_specks(downscale(labels(src, box, pal), width, round((y1 - y0) * s))), ('bottom', 'left'))
    back = np.zeros((64, 64), int)
    sub = img[max(0, img.shape[0] - 62):]           # the top 2 rows stay clear
    if width > 64:                                  # zoomed in: keep the head, cut the left and bottom
        sub = img[:62, img.shape[1] - 64:]
    region = back[64 - sub.shape[0]:, 64 - sub.shape[1]:]
    region[sub >= 0] = sub[sub >= 0] + 1
    return back


def overworld(src, pairs, pal):
    ow = np.zeros((32, 192), int)
    for i, ((a, b), maxw) in enumerate(zip(pairs, (26, 26, 31))):
        s = scale_for([a, b], maxw, 30)
        place(ow[:, 64 * i:64 * i + 32], fit(src, a, pal, s), 16, 31)
        place(ow[:, 64 * i + 32:64 * i + 64], fit(src, b, pal, s), 16, 31)
    return ow


def icon_frames(src, a, b, pal):
    """Both frames in whichever shared icon palette (0-5) matches the art best. Returns the image,
    the palette and its index (the species' iconPalIndex must equal it)."""
    img = np.zeros((64, 32), int)
    s = scale_for([a, b], 31, 28)
    place(img[:32], fit(src, a, pal, s), 16, 30)
    place(img[32:], fit(src, b, pal, s), 16, 29)
    used = pal[img[img > 0] - 1]
    best = min(range(6), key=lambda n: np.min(((used[:, None] - icon_palette(n)[None, 1:]) ** 2).sum(-1), 1).sum())
    ipal = icon_palette(best)
    return to_icon(img, pal, ipal), ipal, best


def write_mon(out, frames, back, ow, icon, ipal, pal16):
    spal = shiny(pal16)
    save(os.path.join(out, 'anim_front.png'), frames, pal16)
    save(os.path.join(out, 'back.png'), back, pal16)
    save(os.path.join(out, 'overworld.png'), ow, pal16)
    save(os.path.join(out, 'icon.png'), icon, ipal)
    for name, p in (('normal.pal', pal16), ('shiny.pal', spal), ('overworld_normal.pal', pal16), ('overworld_shiny.pal', spal)):
        write_pal(os.path.join(out, name), p)


BACK_W = int(os.environ.get('F044_BACK_W', 80))

# --- Mega Rapidash --------------------------------------------------------------------------
D = 'graphics/pokemon/rapidash/mega'
sheet = load(D + '/source/sheet.png')
P = find_poses(sheet[1], grow=2)
assert len(P) == 5, P                              # front, front rearing, back, icon A, icon B
owsrc = load(D + '/source/overworld.png')
O = find_poses(owsrc[1], grow=1)
assert len(O) == 6, O
# F063 (owner): the back is the owner's own over-the-shoulder art, already framed like Rapidash's.
backsrc = load(D + '/source/back.png')
B = find_poses(backsrc[1], grow=2)
assert len(B) == 1, B
# Solarush and Rapidashite share the seeded rng: run the old palette draw only to leave the rng
# where it was, so their outputs stay byte-identical.
start = rng.bit_generator.state
build_palette([(sheet, P[0]), (sheet, P[1]), (sheet, P[2])])
after = rng.bit_generator.state
rng.bit_generator.state = start
pal = build_palette([(sheet, P[0]), (sheet, P[1]), (backsrc, B[0])])
rng.bit_generator.state = after
pal16 = np.vstack([[152, 208, 160], pal])
# 0.11.0 playtest (D112): the icon is the front poses (three-quarter view, facing down-left like
# every other icon; the sheet's icon poses are side-on), the front fills the frame, and the back
# is drawn at Rapidash's zoom (wider than the frame, cut off at the left and bottom).
# F063 (owner): the owner's own icon art, two frames (source/icon.png).
iconsrc = load(D + '/source/icon.png')
I = find_poses(iconsrc[1], grow=2)
assert len(I) == 2, I
icon, ipal, n = icon_frames(iconsrc, I[0], I[1], pal)
write_mon(D, front_frames(sheet, P[0], P[1], pal, 64, 63), back_frame(backsrc, B[0], pal),
          overworld(owsrc, [(O[0], O[1]), (O[2], O[3]), (O[4], O[5])], pal), icon, ipal, pal16)
print('Mega Rapidash: iconPalIndex', n)

# --- Solarush -------------------------------------------------------------------------------
D = 'graphics/pokemon/solarush'
sheet = load(D + '/source/sheet.png', drop_wisps=True)
P = find_poses(sheet[1], grow=1)
assert len(P) == 9, P                              # front, front gallop, old back, 6 overworld
backsrc = load(D + '/source/back.png', drop_wisps=True)
B = find_poses(backsrc[1], grow=2)
B = [max(B, key=lambda b: (b[2] - b[0]) * (b[3] - b[1]))]   # the pose; a wisp's leftover edge is not
pal = build_palette([(sheet, P[0]), (sheet, P[1]), (backsrc, B[0])])
pal16 = np.vstack([[152, 208, 160], pal])
ow = [(P[3], P[4]), (P[5], P[6]), (P[7], P[8])]
# Owner playtest (2026-12-22): the owner's own two-frame icon art (source/icon.png), like Mega
# Rapidash's; the spark wisps around it are dropped as on the sheet.
iconsrc = load(D + '/source/icon.png', drop_wisps=True)
I = find_poses(iconsrc[1], grow=2)
I = sorted(I, key=lambda b: (b[2] - b[0]) * (b[3] - b[1]))[-2:]   # the two poses, not a wisp's leftover
I = sorted(I, key=lambda b: b[0])                                 # left frame first
icon, ipal, n = icon_frames(iconsrc, I[0], I[1], pal)
write_mon(D, front_frames(sheet, P[0], P[1], pal), back_frame(backsrc, B[0], pal),
          overworld(sheet, ow, pal), icon, ipal, pal16)
print('Solarush: iconPalIndex', n)

# --- Rapidashite ----------------------------------------------------------------------------
src = load('graphics/items/source/rapidashite.png')
I = find_poses(src[1], grow=2)
assert len(I) == 1, I
ipal_item = build_palette([(src, I[0])])
item = np.zeros((24, 24), int)
place(item, fit(src, I[0], ipal_item, scale_for(I, 22, 22)), 12, 22)
item_pal16 = np.vstack([[0, 0, 0], ipal_item])
save('graphics/items/icons/rapidashite.png', item, item_pal16)
write_pal('graphics/items/icon_palettes/rapidashite.pal', item_pal16)


if args.preview:
    os.makedirs(args.preview, exist_ok=True)
    for name, path in (('mega', 'graphics/pokemon/rapidash/mega'), ('solarush', 'graphics/pokemon/solarush')):
        tiles = [Image.open(os.path.join(path, f)).convert('RGB') for f in ('anim_front.png', 'back.png', 'overworld.png', 'icon.png')]
        sh = Image.open(os.path.join(path, 'anim_front.png'))
        pal_lines = open(os.path.join(path, 'shiny.pal')).read().split('\n')[3:19]
        sh.putpalette([int(v) for ln in pal_lines for v in ln.split()] + [0] * 720)
        tiles.append(sh.convert('RGB'))
        W = sum(t.width for t in tiles) + 4 * len(tiles)
        sheetimg = Image.new('RGB', (W, 128), (60, 60, 60))
        x = 0
        for t in tiles:
            sheetimg.paste(t, (x, 0)); x += t.width + 4
        sheetimg.resize((W * 4, 512), Image.NEAREST).save(os.path.join(args.preview, name + '.png'))
    Image.open('graphics/items/icons/rapidashite.png').convert('RGB').resize((96, 96), Image.NEAREST).save(os.path.join(args.preview, 'rapidashite.png'))
