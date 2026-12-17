"""Gorochu's graphics (F045): from the owner's sprite sheet, or provisional placeholder art.

Owner's sheet (F045 spec "Sprite deliverables"), on a flat magenta or transparent background, 15 poses:
  top row:    front battle, rear battle, party icon
  middle row: idle down, idle left, idle right, idle up
  bottom row: walk down A, walk down B, walk left A, walk left B, walk right A, walk right B,
              walk up A, walk up B
Put it at graphics/pokemon/gorochu/source/sheet.png and run (from the repo root):
  python3 -I tools/ascension/assets/gorochu_sprites.py [--sheet PATH] [--preview DIR]

Outputs (as F042/F044): anim_front.png (64x128, two frames), back.png (64x64), icon.png (32x64, two
frames in a shared icon palette: the script prints the iconPalIndex the species must use),
overworld.png (192x32: down, down step, up, up step, left, left step; the game mirrors left for
right, so the sheet's right-facing frames are not needed), normal/shiny/overworld palettes.

What the game needs (checked in include/config/overworld.h and the species tables): followers are
off (OW_FOLLOWERS_ENABLED FALSE), but OW_POKEMON_OBJECT_EVENTS is on, so every species has the
6-frame overworld sheet above; the party icon has two frames (the sheet's single icon pose is used
for both, the second raised a pixel, as the game bobs icons); every species needs a shiny palette
(the sheet has none: provisional, the body's orange turns to a dusky rose).

The sheet's ears reach the top of the front pose's cell (spec): every pose is found by its art, not
by grid cells, and the front pose is fitted inside 63x60 with two clear rows at the top, so nothing
is cropped; both front frames share one scale and baseline.

--placeholder: no sheet yet. Raichu's own sprites with a Gorochu palette (orange body, charcoal ears
and tail tip, yellow cheeks). PROVISIONAL art, listed in the F045 spec for replacement.
"""
import argparse
import os
import shutil
import sys

import numpy as np
from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
D = 'graphics/pokemon/gorochu'
BACK_ART_HEIGHT = 84   # the rear pose's height in the back sprite: 62 of 84 rows show
ICON_PAL = None   # --icon-pal: force one of the six shared icon palettes


def write_pal(path, pal16):
    with open(path, 'w', newline='\r\n') as f:
        f.write('JASC-PAL\n0100\n16\n')
        for c in pal16:
            f.write('%d %d %d\n' % tuple(int(v) for v in c))


def read_pal(path):
    lines = open(path).read().split('\n')[3:19]
    return np.array([[int(v) for v in ln.split()] for ln in lines], float)


def gba(c):
    return np.clip(np.round(np.asarray(c, float) / 8) * 8, 0, 248)


def shiny_from(pal16):
    """Provisional shiny: oranges and reds (the body) turn dusky rose; yellows, darks stay."""
    import colorsys
    out = pal16.copy()
    for i, c in enumerate(pal16[1:], 1):
        h, s, v = colorsys.rgb_to_hsv(*(np.asarray(c) / 255))
        if s > 0.45 and v > 0.35 and (h < 0.09 or h > 0.95):
            out[i] = gba(np.array(colorsys.hsv_to_rgb((h - 0.07) % 1, s * 0.75, v)) * 255)
    return out


# Raichu's palette entries (graphics/pokemon/raichu/normal.pal) and their Gorochu colours.
PLACEHOLDER_MAP = {
    2: (255, 232, 200),   # cream belly, a little warmer
    3: (232, 192, 152),
    4: (248, 120, 32),    # body orange (Raichu's bright orange)
    5: (216, 72, 32),     # body shade
    6: (168, 48, 32),     # deep shade
    7: (112, 40, 40),
    8: (64, 32, 40),      # darkest brown: charcoal
    9: (248, 216, 64),    # Raichu's yellow (cheeks, ear insides, tail bolt): electric yellow
    10: (240, 168, 24),
    11: (88, 56, 48),     # dark brown (ears, tail): charcoal
    12: (72, 48, 48),
    13: (232, 200, 24),   # red cheeks: yellow (an electric spark against the fire body)
}


def placeholder():
    os.makedirs(D, exist_ok=True)
    src = 'graphics/pokemon/raichu'
    for f in ('anim_front.png', 'back.png', 'icon.png', 'overworld.png', 'footprint.png'):
        shutil.copy(os.path.join(src, f), os.path.join(D, f))
    pal = read_pal(os.path.join(src, 'normal.pal'))
    for i, c in PLACEHOLDER_MAP.items():
        pal[i] = gba(c)
    for f in ('anim_front.png', 'back.png', 'overworld.png'):
        im = Image.open(os.path.join(D, f))
        im.putpalette([int(v) for v in pal.reshape(-1)] + [0] * (768 - 48))
        im.save(os.path.join(D, f))
    spal = shiny_from(pal)
    for name, p in (('normal.pal', pal), ('shiny.pal', spal), ('overworld_normal.pal', pal), ('overworld_shiny.pal', spal)):
        write_pal(os.path.join(D, name), p)
    print('placeholder: Raichu sprites with a Gorochu palette; iconPalIndex 0 (Raichu\'s icon)')


def from_sheet(path):
    # The F044 helpers (pose finding, palette fitting, downscaling, outline) are shared.
    sys.argv = [sys.argv[0]]
    import importlib.util
    spec = importlib.util.spec_from_file_location('f044', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'f044_sprites.py'))
    src_text = open(spec.origin).read()
    helpers = src_text.split('# --- Mega Rapidash')[0]
    ns = {'__name__': 'f044_helpers'}
    exec(compile(helpers, spec.origin, 'exec'), ns)

    sheet = ns['load'](path)
    P = ns['find_poses'](sheet[1], grow=1)
    if len(P) != 15:
        sys.exit('expected 15 poses on the sheet (3 + 4 + 8), found %d: %s' % (len(P), P))
    front, rear, icon = P[0], P[1], P[2]
    idle = dict(zip(('down', 'left', 'right', 'up'), P[3:7]))
    walk = dict(zip(('down', 'left', 'right', 'up'), (P[7:9], P[9:11], P[11:13], P[13:15])))
    # Clipping check: art touching the sheet's own edge was cut off before it reached us.
    H, W = sheet[1].shape
    for name, b in (('front', front), ('rear', rear), ('icon', icon)):
        if b[1] <= 0 or b[0] <= 0 or b[2] >= W:
            print('warning: the %s pose touches the sheet edge at %s: it may be cropped in the source' % (name, b))
    pal = ns['build_palette']([(sheet, front), (sheet, rear)])
    pal16 = np.vstack([[152, 208, 160], pal])
    # Front: one pose, both frames (the second is the same art: the species animates by movement).
    frames = np.zeros((128, 64), int)
    s = ns['scale_for']([front], 63, 60)
    f = ns['fit'](sheet, front, pal, s)
    ns['place'](frames[:64], f, 32, 62)
    ns['place'](frames[64:], f, 32, 62)
    # Back: like the other back sprites, an over-the-shoulder view: the rear pose scaled up so its top
    # three quarters fill the frame (BACK_ART_HEIGHT px for the whole pose), its left edge whole, the
    # bottom and the tail on the right running off the frame. Two clear rows at the top.
    x0, y0, x1, y1 = rear
    s_back = BACK_ART_HEIGHT / (y1 - y0)
    full = ns['outline'](ns['drop_specks'](ns['downscale'](ns['labels'](sheet, rear, pal), round((x1 - x0) * s_back), BACK_ART_HEIGHT)))
    back = np.zeros((64, 64), int)
    cut = full[:62, :64]
    region = back[2:2 + cut.shape[0], :cut.shape[1]]
    region[cut >= 0] = cut[cut >= 0] + 1
    # Overworld: down idle/step, up idle/step, left idle/step; every frame on one baseline.
    pairs = [(idle['down'], walk['down'][0]), (idle['up'], walk['up'][0]), (idle['left'], walk['left'][0])]
    # The sheet draws the walk frames smaller than the idle ones: fit every frame to the same height
    # on its own (32x32 cells, one baseline) rather than one scale per pair, as F044's helper does.
    ow = np.zeros((32, 192), int)
    for i, (a, b) in enumerate(pairs):
        for j, pose in enumerate((a, b)):
            ns['place'](ow[:, 64 * i + 32 * j:64 * i + 32 * j + 32], ns['fit'](sheet, pose, pal, ns['scale_for']([pose], 31, 29)), 16, 31)
    img = np.zeros((64, 32), int)
    # F064 (owner playtest): the sheet's "party icon" pose is a head close-up, which reads as noise at
    # 32x32. Like Raichu's, the icon is the whole Pokemon: the left-facing idle pose.
    icon = idle['left']
    si = ns['scale_for']([icon], 31, 25)   # top row >= 5: the party slot covers higher rows
    fi = ns['fit'](sheet, icon, pal, si)
    ns['place'](img[:32], fi, 16, 30)
    ns['place'](img[32:], fi, 16, 29)
    used = pal[img[img > 0] - 1]
    best = ICON_PAL if ICON_PAL is not None else min(range(6), key=lambda n: np.min(((used[:, None] - ns['icon_palette'](n)[None, 1:]) ** 2).sum(-1), 1).sum())
    ipal = ns['icon_palette'](best)
    iconimg = ns['to_icon'](img, pal, ipal)
    spal = shiny_from(pal16)
    ns['save'](os.path.join(D, 'anim_front.png'), frames, pal16)
    ns['save'](os.path.join(D, 'back.png'), back, pal16)
    ns['save'](os.path.join(D, 'overworld.png'), ow, pal16)
    ns['save'](os.path.join(D, 'icon.png'), iconimg, ipal)
    for name, p in (('normal.pal', pal16), ('shiny.pal', spal), ('overworld_normal.pal', pal16), ('overworld_shiny.pal', spal)):
        write_pal(os.path.join(D, name), p)
    if not os.path.exists(os.path.join(D, 'footprint.png')):
        shutil.copy('graphics/pokemon/raichu/footprint.png', os.path.join(D, 'footprint.png'))
    print('Gorochu: from %s; iconPalIndex %d (set .iconPalIndex in its species entry)' % (path, best))


def preview(out):
    os.makedirs(out, exist_ok=True)
    tiles = [Image.open(os.path.join(D, f)).convert('RGB') for f in ('anim_front.png', 'back.png', 'overworld.png', 'icon.png')]
    sh = Image.open(os.path.join(D, 'anim_front.png'))
    sh.putpalette([int(v) for v in read_pal(os.path.join(D, 'shiny.pal')).reshape(-1)] + [0] * 720)
    tiles.append(sh.convert('RGB'))
    W = sum(t.width for t in tiles) + 4 * len(tiles)
    img = Image.new('RGB', (W, 128), (60, 60, 60))
    x = 0
    for t in tiles:
        img.paste(t, (x, 0))
        x += t.width + 4
    img.resize((W * 4, 512), Image.NEAREST).save(os.path.join(out, 'gorochu.png'))


if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('--sheet', default=os.path.join(D, 'source', 'sheet.png'))
    ap.add_argument('--placeholder', action='store_true', help='provisional art from Raichu (no sheet yet)')
    ap.add_argument('--icon-pal', type=int, choices=range(6), help='use this shared icon palette (default: the closest)')
    ap.add_argument('--preview', help='write a 4x preview of every output in this folder')
    a = ap.parse_args()
    ICON_PAL = a.icon_pal
    if a.placeholder:
        placeholder()
    elif os.path.exists(a.sheet):
        from_sheet(a.sheet)
    else:
        sys.exit('no sheet at %s (use --placeholder for provisional art)' % a.sheet)
    if a.preview:
        preview(a.preview)
