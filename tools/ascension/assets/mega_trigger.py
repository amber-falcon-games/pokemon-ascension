"""The Mega Evolution trigger (F064, owner playtest): a round button in the style of the 3DS games'
MEGA EVOLUTION button: a dark disc, a ring (grey while off, a rainbow once armed) and the DNA helix
in the middle (taken from the upstream trigger art). 32x64: frame 0 off, frame 1 armed, as before.

Run from the repo root:  python3 -I tools/ascension/assets/mega_trigger.py [--preview PATH]
Writes graphics/battle_interface/mega_trigger.png (the upstream art is kept in git history).
"""
import argparse
import math
import subprocess

from PIL import Image

OUT = 'graphics/battle_interface/mega_trigger.png'
UPSTREAM_REV = '7c1b292af8'   # the commit before F064: its trigger supplies the helix

PAL = [
    (185, 207, 163),  # 0 transparent
    (24, 24, 32),     # 1 outline
    (44, 48, 64),     # 2 disc
    (70, 76, 96),     # 3 disc highlight
    (150, 150, 160),  # 4 ring off (dark)
    (200, 200, 208),  # 5 ring off (light)
    (248, 248, 248),  # 6 white
    (240, 64, 64),    # 7 red
    (248, 152, 48),   # 8 orange
    (248, 224, 64),   # 9 yellow
    (96, 216, 80),    # 10 green
    (64, 208, 232),   # 11 cyan
    (72, 112, 240),   # 12 blue
    (176, 88, 232),   # 13 violet
    (240, 96, 200),   # 14 pink
    (120, 124, 140),  # 15 helix off shade
]
RAINBOW = [7, 8, 9, 10, 11, 12, 13, 14]
C = 15.5
R_OUT, R_RING = 14.6, 11.2


def helix_masks():
    """The upstream helix: (frame 0 pixel set, frame 1 colour per pixel), recentred."""
    import io
    raw = subprocess.run(['git', 'show', '%s:%s' % (UPSTREAM_REV, OUT)], capture_output=True, check=True).stdout
    up = Image.open(io.BytesIO(raw))
    off, on = {}, {}
    for y in range(32):
        for x in range(32):
            a = up.getpixel((x, y))
            if a in (1, 2):
                off[(x, y)] = a
            b = up.getpixel((x, y + 32))
            if b >= 7:
                on[(x, y)] = b
    xs = [p[0] for p in list(off) + list(on)]
    ys = [p[1] for p in list(off) + list(on)]
    dx = 16 - (min(xs) + max(xs) + 1) // 2
    dy = 16 - (min(ys) + max(ys) + 1) // 2
    return ({(x + dx, y + dy): v for (x, y), v in off.items()},
            {(x + dx, y + dy): v for (x, y), v in on.items()}, up.getpalette()[:48])


def frame(armed, off, on, uppal):
    img = Image.new('P', (32, 32), 0)
    for y in range(32):
        for x in range(32):
            d = math.hypot(x + 0.5 - 16, y + 0.5 - 16)
            if d > R_OUT + 1:
                continue
            if d > R_OUT:
                c = 1
            elif d > R_RING:
                if armed:
                    ang = (math.degrees(math.atan2(y + 0.5 - 16, x + 0.5 - 16)) + 90) % 360
                    c = RAINBOW[int(ang / 45) % 8]
                else:
                    c = 5 if (y < 16) else 4
            elif d > R_RING - 1:
                c = 1
            else:
                c = 3 if (x + y < 22 and d > R_RING - 3) else 2
            img.putpixel((x, y), c)
    # the helix: white while off; its upstream rainbow colours, matched to this palette, once armed
    def nearest(rgb):
        return min(range(7, 15), key=lambda i: sum((a - b) ** 2 for a, b in zip(PAL[i], rgb)))
    if armed:
        for (x, y), v in on.items():
            img.putpixel((x, y), nearest(tuple(uppal[v * 3:v * 3 + 3])))
    else:
        for (x, y), v in off.items():
            img.putpixel((x, y), 6 if v == 1 else 15)
    return img


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--preview')
    a = ap.parse_args()
    off, on, uppal = helix_masks()
    out = Image.new('P', (32, 64), 0)
    out.paste(frame(False, off, on, uppal), (0, 0))
    out.paste(frame(True, off, on, uppal), (0, 32))
    flat = [v for c in PAL for v in c]
    out.putpalette(flat + [0] * (768 - len(flat)))
    out.save(OUT, transparency=0)
    if a.preview:
        out.convert('RGB').resize((32 * 8, 64 * 8), Image.NEAREST).save(a.preview)
    print('wrote', OUT)


if __name__ == '__main__':
    main()
