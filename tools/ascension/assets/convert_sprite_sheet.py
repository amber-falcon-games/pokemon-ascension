"""Convert a generated sprite sheet (flat magenta background, 9 frames in one row) into a GBA
overworld sheet: each frame scaled to --height game pixels tall, every pixel the most common colour
of its cell from one shared palette (k-means, GBA 5-bit, near duplicates merged; index 0
transparent), centred on the head in frames of --frame-width x 32, feet on row --bottom.
Frames are found automatically as runs of non-magenta columns (or given with --segs).

Assets (D086, at the proportions of Emerald's adult NPCs, 14-16 x 20-21): A17/A18 the Convergence
observers (--frame-width 16 --height 21 --bottom 30 --xscale 1.45); A02 Volo (--frame-width 32
--height 21 --bottom 31 --xscale 1.35 --colours 14, from his previous sheet drawn x8 on magenta, as
the original render was not kept). Check the result on screen.

Usage: python3 -I tools/ascension/assets/convert_sprite_sheet.py SRC.png OUT_NAME [options]
Writes OUT_NAME.png (indexed, 16 colours), OUT_NAME.pal (JASC) and OUT_NAME_x4.png (a preview).
"""
import argparse
from PIL import Image
import numpy as np

ap = argparse.ArgumentParser()
ap.add_argument('src')
ap.add_argument('out')
ap.add_argument('--frame-width', type=int, default=32)
ap.add_argument('--height', type=int, default=26)
ap.add_argument('--bottom', type=int, default=31, help='the row the feet stand on')
ap.add_argument('--colours', type=int, default=15)
ap.add_argument('--xscale', type=float, default=1.0,
                help='widen (>1) or narrow the figure relative to its height')
ap.add_argument('--segs', help='x0:x1,x0:x1,... (default: found automatically)')
args = ap.parse_args()

rng = np.random.default_rng(1)
HEIGHT, FW = args.height, args.frame_width
A = np.array(Image.open(args.src).convert('RGB')).astype(float)
R, G, B = A[:, :, 0], A[:, :, 1], A[:, :, 2]
bgmask = ((R - G) > 50) & ((B - G) > 50)          # magenta and its anti-aliased fringe

if args.segs:
    segs = [tuple(int(v) for v in s.split(':')) for s in args.segs.split(',')]
else:
    col = (~bgmask).sum(0) > 2
    segs, x = [], 0
    while x < len(col):
        if col[x]:
            s = x
            while x < len(col) and col[x]:
                x += 1
            segs.append((s, x))
        x += 1
assert len(segs) == 9, segs

fg = A[~bgmask].reshape(-1, 3)
samp = fg[rng.choice(len(fg), min(60000, len(fg)), replace=False)]


def kmeans(k):
    C = [samp[rng.integers(len(samp))]]
    for _ in range(k - 1):
        d = np.min(((samp[:, None, :] - np.array(C)[None]) ** 2).sum(-1), 1)
        C.append(samp[rng.choice(len(samp), p=d / d.sum())])
    C = np.array(C)
    for _ in range(40):
        lab = np.argmin(((samp[:, None, :] - C[None]) ** 2).sum(-1), 1)
        C = np.array([samp[lab == j].mean(0) if (lab == j).any() else C[j] for j in range(k)])
    return C


C = np.clip(np.round(kmeans(args.colours) / 8) * 8, 0, 248)
keep = []
for c in C[np.argsort(C.sum(1))]:
    if all(np.abs(c - k).sum() > 36 for k in keep):
        keep.append(c)
pal = np.array(keep)
print(len(pal), [tuple(int(v) for v in c) for c in pal])


def nearest(c):
    return np.argmin(((pal[None, :, :] - c[:, None, :]) ** 2).sum(-1), axis=1)


# One scale for every frame (from the tallest), so walking frames keep the standing size.
heights = []
for (x0, x1) in segs:
    ys = np.where((~bgmask[:, x0:x1]).any(1))[0]
    heights.append((ys[0], ys[-1] + 1))
s = max(y1 - y0 for y0, y1 in heights) / float(HEIGHT)

frames = []
for (x0, x1), (y0, y1) in zip(segs, heights):
    sx = s / args.xscale
    h = int(round((y1 - y0) / s)); w = int(round((x1 - x0) / sx))
    out = np.zeros((h, w), int)
    for r in range(h):
        for c in range(w):
            ya, yb = int(y1 - (h - r) * s), int(y1 - (h - r - 1) * s)
            xa, xb = int(x0 + c * sx), int(x0 + (c + 1) * sx)
            cell = A[ya:yb, xa:xb].reshape(-1, 3); m = bgmask[ya:yb, xa:xb].reshape(-1)
            if m.mean() > 0.5:
                continue
            out[r, c] = np.bincount(nearest(cell[~m]), minlength=len(pal)).argmax() + 1
    frames.append(out)

sheet = np.zeros((32, FW * 9), int)
for i, f in enumerate(frames):
    h = f.shape[0]
    cols = np.where((f[:max(1, h * 3 // 8)] > 0).any(0))[0]
    off = int(round((FW - 1) / 2 - (cols[0] + cols[-1]) / 2))
    for c in range(f.shape[1]):
        if 0 <= c + off < FW:
            sheet[args.bottom + 1 - h:args.bottom + 1, i * FW + c + off] = f[:, c]

palette = [(255, 0, 255)] + [tuple(int(v) for v in p) for p in pal]
palette += [(0, 0, 0)] * (16 - len(palette))
img = Image.fromarray(sheet.astype(np.uint8), 'P'); flat = []
for p in palette:
    flat.extend(p)
img.putpalette(flat + [0] * (768 - len(flat)))
img.save(args.out + '.png', transparency=0)
with open(args.out + '.pal', 'w', newline='\r\n') as fh:
    fh.write('JASC-PAL\n0100\n16\n' + ''.join('%d %d %d\n' % p for p in palette))
img.convert('RGB').resize((FW * 9 * 4, 128), Image.NEAREST).save(args.out + '_x4.png')
print('colours used', len(np.unique(sheet)) - 1)
