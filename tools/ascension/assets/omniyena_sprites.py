"""Convert the owner's Omniyena sprite sheet (F042, asset a052) into the game's Pokémon graphics.

The sheet (flat magenta background) has two large poses on top (front, back) and four overworld
idle poses below (down, up, left, right). This writes, in graphics/pokemon/omniyena/:
  anim_front.png  64x128, two 64x64 frames: idle and attack (sheet 2); with one sheet, the idle pose
                  twice, the second a pixel lower
  back.png        64x64
  icon.png        32x64, two frames, in the shared icon palette 2 (iconPalIndex 2)
  overworld.png   192x32: down, down step, up, up step, left, left step (east mirrors west); the step
                  frames are sheet 2's walk frames (with one sheet, the idle pose a pixel higher)
  normal.pal / shiny.pal and overworld_normal.pal / overworld_shiny.pal (the same colours)

Each target pixel takes the most common palette colour of its source cell (the outline colour
counts double so thin outlines survive), then the silhouette edge is outlined, as GBA sprites are.
Palette: k-means over the front and back poses, GBA 5-bit, the reds kept as their own entries;
index 0 is transparent. The shiny palette recolours the mane gold and the body navy (D085-6).

Usage: python3 -I tools/ascension/assets/omniyena_sprites.py SHEET [--sheet2 SHEET2] [--back BACK] [--out DIR] [--preview FILE]
The game's files: source/sheet.png with --sheet2 source/sheet2.png (front poses, overworld) and
--back source/back.png (the over-the-shoulder back sprite, owner playtest 2).
"""
import argparse
import colorsys
import os
from PIL import Image
import numpy as np

ap = argparse.ArgumentParser()
ap.add_argument('sheet')
ap.add_argument('--sheet2', help='the owner\'s second sheet: idle and attack front poses, then 8 overworld '
                'walk frames (down A/B, up A/B, left A/B, right A/B); its poses replace the first sheet\'s')
ap.add_argument('--back', help='the owner\'s back sprite: one over-the-shoulder pose on a square canvas drawn '
                'on a 64x64 grid (magenta background); it replaces the sheet\'s back pose, which is cropped')
ap.add_argument('--out', default='graphics/pokemon/omniyena')
ap.add_argument('--preview', help='also write a 4x preview of every output here')
args = ap.parse_args()

rng = np.random.default_rng(1)
A = np.array(Image.open(args.sheet).convert('RGB')).astype(float)
if args.sheet2:                                    # stack the sheets: one canvas, poses in reading order
    A2 = np.array(Image.open(args.sheet2).convert('RGB')).astype(float)
    W = max(A.shape[1], A2.shape[1])
    pad = lambda a: np.concatenate([a, np.tile([255.0, 0, 255], (a.shape[0], W - a.shape[1], 1))], 1)
    A = np.concatenate([pad(A), np.tile([255.0, 0, 255], (16, W, 1)), pad(A2)], 0)
BACK_RECT = None
if args.back:                                      # below the sheets; the whole canvas maps to the 64x64 frame
    A3 = np.array(Image.open(args.back).convert('RGB')).astype(float)
    assert A3.shape[0] == A3.shape[1], 'the back sprite canvas must be square'
    W = max(A.shape[1], A3.shape[1])
    pad = lambda a: np.concatenate([a, np.tile([255.0, 0, 255], (a.shape[0], W - a.shape[1], 1))], 1)
    top = A.shape[0] + 16
    A = np.concatenate([pad(A), np.tile([255.0, 0, 255], (16, W, 1)), pad(A3)], 0)
    BACK_RECT = (0, top, A3.shape[1], top + A3.shape[0])
R, G, B = A[:, :, 0], A[:, :, 1], A[:, :, 2]
BG = ((R - G) > 50) & ((B - G) > 50)          # magenta and its anti-aliased fringe


def runs(mask):
    out, i = [], 0
    while i < len(mask):
        if mask[i]:
            s = i
            while i < len(mask) and mask[i]:
                i += 1
            out.append((s, i))
        i += 1
    return out


def find_poses():
    """Bands of rows with art, then runs of columns in each band, each trimmed to its art."""
    poses = []
    for y0, y1 in runs((~BG).sum(1) > 2):
        for x0, x1 in runs((~BG[y0:y1]).sum(0) > 2):
            if x1 - x0 < 16:
                continue
            ys = runs((~BG[y0:y1, x0:x1]).sum(1) > 0)
            poses.append((x0, y0 + ys[0][0], x1, y0 + ys[-1][1]))
    assert len(poses) == (16 if args.sheet2 else 6) + (1 if args.back else 0), poses
    return poses


POSES = find_poses()
if args.sheet2:
    BACK = POSES[1]
    FRONT, FRONT2 = POSES[6], POSES[7]
    OW = [(POSES[8], POSES[9]), (POSES[10], POSES[11]), (POSES[12], POSES[13])]   # down, up, left
else:
    FRONT, BACK = POSES[0], POSES[1]
    FRONT2 = None
    OW = [(p, None) for p in POSES[2:5]]
if args.back:
    BACK = POSES[-1]


def gba(c):
    return np.clip(np.round(np.asarray(c) / 8) * 8, 0, 248)


def build_palette(boxes, k=13):
    px = np.concatenate([A[y0:y1, x0:x1][~BG[y0:y1, x0:x1]] for x0, y0, x1, y1 in boxes])
    red = (px[:, 0] - px[:, 1] > 70) & (px[:, 0] - px[:, 2] > 50)
    reds = px[red]
    rest = px[~red]
    samp = rest[rng.choice(len(rest), min(60000, len(rest)), replace=False)]
    C = [samp[rng.integers(len(samp))]]
    for _ in range(k - 1):
        d = np.min(((samp[:, None, :] - np.array(C)[None]) ** 2).sum(-1), 1)
        C.append(samp[rng.choice(len(samp), p=d / d.sum())])
    C = np.array(C)
    for _ in range(40):
        lab = np.argmin(((samp[:, None, :] - C[None]) ** 2).sum(-1), 1)
        C = np.array([samp[lab == j].mean(0) if (lab == j).any() else C[j] for j in range(k)])
    light = reds.sum(1) > np.median(reds.sum(1))
    cols = [gba(c) for c in C] + [gba(reds[light].mean(0)), gba(reds[~light].mean(0))]
    cols.sort(key=lambda c: c.sum())               # darkest first: index 1 is the outline
    return np.array(cols)


def labels(box, pal):
    x0, y0, x1, y1 = box
    a = A[y0:y1, x0:x1]
    lab = np.argmin(((a[:, :, None, :] - pal[None, None]) ** 2).sum(-1), 2)
    lab[BG[y0:y1, x0:x1]] = -1
    return lab


def downscale(lab, w, h):
    """Cell majority (outline weighted double); a cell more than half background is transparent."""
    sh, sw = lab.shape
    out = np.full((h, w), -1)
    for ty in range(h):
        for tx in range(w):
            c = lab[ty * sh // h:max(ty * sh // h + 1, (ty + 1) * sh // h), tx * sw // w:max(tx * sw // w + 1, (tx + 1) * sw // w)]
            if (c < 0).mean() > 0.5:
                continue
            v = c[c >= 0]
            counts = np.bincount(v, minlength=16).astype(float)
            counts[0] *= 2
            out[ty, tx] = counts.argmax()
    return out


def outline(img, cut=False):
    """Every opaque pixel on the silhouette edge becomes the outline colour (index 1). cut: the art
    runs off the frame's bottom and left (a back sprite's crop), so those edges get no outline."""
    o = img.copy()
    h, w = img.shape
    for y in range(h):
        for x in range(w):
            if img[y, x] < 0:
                continue
            for dy, dx in ((-1, 0), (1, 0), (0, -1), (0, 1)):
                yy, xx = y + dy, x + dx
                if not (0 <= yy < h and 0 <= xx < w):
                    if not cut or yy < 0 or xx >= w:
                        o[y, x] = 0
                elif img[yy, xx] < 0:
                    o[y, x] = 0
    return o


def scale_for(boxes, maxw, maxh):
    return min(min(maxw / (b[2] - b[0]), maxh / (b[3] - b[1])) for b in boxes)


def fit(box, pal, maxw, maxh, s=None):
    x0, y0, x1, y1 = box
    if s is None:
        s = scale_for([box], maxw, maxh)
    w, h = max(1, round((x1 - x0) * s)), max(1, round((y1 - y0) * s))
    return outline(downscale(labels(box, pal), w, h))


def place(canvas, img, cx, bottom):
    h, w = img.shape
    x, y = cx - w // 2, bottom - h + 1
    region = canvas[y:y + h, x:x + w]
    region[img >= 0] = img[img >= 0] + 1          # palette index 0 is transparent


def save(path, idx, pal16):
    im = Image.fromarray(idx.astype(np.uint8), 'P')
    im.putpalette([int(v) for v in pal16.reshape(-1)] + [0] * (768 - 48))
    im.save(path)


def write_pal(path, pal16):
    with open(path, 'w', newline='\r\n') as f:
        f.write('JASC-PAL\n0100\n16\n')
        for c in pal16:
            f.write('%d %d %d\n' % tuple(int(v) for v in c))


def shiny(pal16):
    """Silver mane to pale gold, charcoal body to navy; reds and the outline stay."""
    out = pal16.copy()
    for i, c in enumerate(pal16[1:], 1):
        r, g, b = c / 255
        h, l, s = colorsys.rgb_to_hls(r, g, b)
        if s > 0.35 and (r - g) > 0.2:             # the red markings
            continue
        if l < 0.12:                               # the outline
            continue
        if l > 0.55:
            nr, ng, nb = colorsys.hls_to_rgb(0.13, l, 0.55)
        else:
            nr, ng, nb = colorsys.hls_to_rgb(0.62, l, 0.40)
        out[i] = gba(np.array([nr, ng, nb]) * 255)
    return out


pal = build_palette([FRONT, BACK] + ([FRONT2] if FRONT2 else []))
pal16 = np.vstack([[152, 208, 160], pal])           # index 0: Mightyena's transparent green
assert len(pal16) == 16

frames = np.zeros((128, 64), int)
if FRONT2:
    # Both poses at one scale, feet on row 62 and the hindquarters on the same column.
    s = scale_for([FRONT, FRONT2], 62, 58)
    front, front2 = fit(FRONT, pal, 0, 0, s), fit(FRONT2, pal, 0, 0, s)
    place(frames[:64], front, 63 - front.shape[1] + front.shape[1] // 2, 62)
    place(frames[64:], front2, 63 - front2.shape[1] + front2.shape[1] // 2, 62)
else:
    front = fit(FRONT, pal, 62, 58)
    place(frames[:64], front, 32, 62)
    place(frames[64:], front, 32, 63)                # second frame: a pixel lower
# Back: over the shoulder, as the game's back sprites are: the sheet's rear pose cropped to its head,
# mane and shoulders (BACK_CROP: left, bottom as fractions of the pose), filling the frame's width
# with the head at the right, running off the bottom and left edges.
if BACK_RECT:
    # The owner's back sprite is drawn for the frame: its whole canvas becomes the 64x64 frame, one grid
    # cell to a pixel. Its fur may run off the bottom and the bottom-left, so those edges stay open.
    backimg = np.zeros((64, 64), int)
    back = outline(downscale(labels(BACK_RECT, pal), 64, 64), cut=True)
    backimg[back >= 0] = back[back >= 0] + 1
else:
    BACK_CROP = (0.38, 0.58)
    x0, y0, x1, y1 = BACK
    crop = (x0 + round((x1 - x0) * BACK_CROP[0]), y0, x1, y0 + round((y1 - y0) * BACK_CROP[1]))
    bs = 66 / (crop[2] - crop[0])
    bw, bh = round((crop[2] - crop[0]) * bs), round((crop[3] - crop[1]) * bs)
    back = outline(downscale(labels(crop, pal), bw, bh), cut=True)
    backimg = np.zeros((64, 64), int)
    sub = back[max(0, bh - 62):, max(0, bw - 63):]            # the top 2 rows and right column stay clear
    region = backimg[64 - sub.shape[0]:, 63 - sub.shape[1]:63]
    region[sub >= 0] = sub[sub >= 0] + 1

ow = np.zeros((32, 192), int)
for i, ((box, box2), maxw) in enumerate(zip(OW, (24, 24, 30))):
    s = scale_for([box] + ([box2] if box2 else []), maxw, 28)
    place(ow[:, 64 * i:64 * i + 32], fit(box, pal, 0, 0, s), 16, 31)
    if box2:
        place(ow[:, 64 * i + 32:64 * i + 64], fit(box2, pal, 0, 0, s), 16, 31)
    else:
        place(ow[:, 64 * i + 32:64 * i + 64], fit(box, pal, 0, 0, s), 16, 30)   # a pixel higher

# Icon: the front pose in the shared icon palette 2.
iconpal = []
for line in open('graphics/pokemon/icon_palettes/pal2.pal').read().split('\n')[3:19]:
    iconpal.append([int(v) for v in line.split()])
iconpal = np.array(iconpal, float)
# Only the palette's greys and its red: its blues and purples would tint the mane.
ICON_GREYS = [i for i in range(1, 16) if np.ptp(iconpal[i]) <= 12]
ICON_RED = 1 + int(np.argmin(((iconpal[1:] - [246, 98, 82]) ** 2).sum(1)))


def icon_index(c):
    if c[0] - c[1] > 70 and c[0] - c[2] > 50:
        return ICON_RED
    lum = c.mean() * 1.15                          # icons read lighter than the battle sprite
    return min(ICON_GREYS, key=lambda i: abs(iconpal[i].mean() - lum))


small = fit(FRONT, pal, 30, 26)
icon = np.zeros((64, 32), int)
for frame, bottom in ((0, 29), (1, 28)):
    sub = np.full((32, 32), -1)
    h, w = small.shape
    sub[bottom - h + 1:bottom + 1, 16 - w // 2:16 - w // 2 + w] = small
    for y in range(32):
        for x in range(32):
            if sub[y, x] >= 0:
                c = pal[sub[y, x]]
                icon[32 * frame + y, x] = icon_index(c)

os.makedirs(args.out, exist_ok=True)
spal = shiny(pal16)
save(os.path.join(args.out, 'anim_front.png'), frames, pal16)
save(os.path.join(args.out, 'back.png'), backimg, pal16)
save(os.path.join(args.out, 'overworld.png'), ow, pal16)
save(os.path.join(args.out, 'icon.png'), icon, iconpal)
for name, p in (('normal.pal', pal16), ('shiny.pal', spal), ('overworld_normal.pal', pal16), ('overworld_shiny.pal', spal)):
    write_pal(os.path.join(args.out, name), p)
print('poses', POSES)
print('front', front.shape, 'back', back.shape)

if args.preview:
    tiles = []
    for name in ('anim_front.png', 'back.png', 'overworld.png', 'icon.png'):
        tiles.append(Image.open(os.path.join(args.out, name)).convert('RGB'))
    sh = Image.open(os.path.join(args.out, 'anim_front.png'))
    sh.putpalette([int(v) for v in spal.reshape(-1)] + [0] * (768 - 48))
    tiles.append(sh.convert('RGB'))
    W = sum(t.width for t in tiles) + 4 * len(tiles)
    H = max(t.height for t in tiles)
    sheet = Image.new('RGB', (W, H), (60, 60, 60))
    x = 0
    for t in tiles:
        sheet.paste(t, (x, 0))
        x += t.width + 4
    sheet.resize((W * 4, H * 4), Image.NEAREST).save(args.preview)
