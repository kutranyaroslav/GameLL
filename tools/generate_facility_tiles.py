#!/usr/bin/env python3
"""Draws the FacilityTiles tileset: 32x32 pixel-art tiles for an underground
research facility in a cold palette with red accents.

Writes GameLL/Assets/Tilemaps/Facility/FacilityTiles.png (8 x 8 tiles) and
GameLL/nav/FacilityTiles.cfg. Deterministic (fixed seed); edit and re-run to
change the art.

    python3 tools/generate_facility_tiles.py
"""
import os
import random

from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'GameLL')
T = 32

# Palette: cold steel and concrete, a few warm whites, and the accent red.
INK = (10, 11, 14)
STEEL = [(23, 27, 32), (35, 40, 47), (47, 54, 63), (62, 71, 82), (86, 96, 106), (120, 129, 137), (160, 167, 172)]
CONCRETE = [(35, 39, 37), (47, 52, 49), (60, 66, 62), (75, 81, 76), (93, 99, 93)]
# Pale two-tone institutional walls: dark green-grey wainscot, pale upper wall.
WALL = [(40, 46, 43), (60, 70, 65), (84, 95, 88), (140, 146, 134), (170, 175, 162), (196, 199, 186)]
RED = [(74, 13, 16), (120, 22, 26), (176, 32, 36), (226, 64, 56)]
CREAM = (206, 198, 176)
CYAN = [(22, 52, 54), (40, 102, 100), (92, 180, 168), (170, 232, 220)]
BLOOD = [(40, 6, 8), (70, 10, 13), (98, 16, 19)]

rng = random.Random(4471)


def new_tile():
    return Image.new('RGBA', (T, T), (0, 0, 0, 0))


def noise(tile, colors, amount, box=(0, 0, T, T)):
    px = tile.load()
    for _ in range(amount):
        x, y = rng.randrange(box[0], box[2]), rng.randrange(box[1], box[3])
        px[x, y] = rng.choice(colors) + (255,)


def bevel(draw, box, light, dark):
    x0, y0, x1, y1 = box
    draw.line([(x0, y0), (x1, y0)], fill=light)
    draw.line([(x0, y0), (x0, y1)], fill=light)
    draw.line([(x0, y1), (x1, y1)], fill=dark)
    draw.line([(x1, y0), (x1, y1)], fill=dark)


def steel_plate(rivets=True, shade=0):
    tile = new_tile()
    d = ImageDraw.Draw(tile)
    base = STEEL[2 + shade]
    d.rectangle([0, 0, T - 1, T - 1], fill=base)
    noise(tile, [STEEL[1 + shade], STEEL[3 + shade]], 60)
    bevel(d, (0, 0, T - 1, T - 1), STEEL[4 + shade], STEEL[0 + shade])
    d.line([(1, 15), (30, 15)], fill=STEEL[1 + shade])
    d.line([(1, 16), (30, 16)], fill=STEEL[3 + shade])
    if rivets:
        for x, y in [(3, 3), (28, 3), (3, 28), (28, 28), (3, 12), (28, 19)]:
            d.point((x, y), fill=STEEL[5])
            d.point((x + 1, y + 1), fill=STEEL[0])
    return tile


def grate():
    tile = steel_plate(rivets=False, shade=-1)
    d = ImageDraw.Draw(tile)
    for y in range(4, 28, 4):
        d.line([(4, y), (27, y)], fill=INK)
        d.line([(4, y + 1), (27, y + 1)], fill=STEEL[0])
    bevel(d, (3, 3, 28, 28), STEEL[0], STEEL[4])
    return tile


def concrete(cracked=False, shade=0):
    tile = new_tile()
    d = ImageDraw.Draw(tile)
    d.rectangle([0, 0, T - 1, T - 1], fill=CONCRETE[2 + shade])
    noise(tile, [CONCRETE[1 + shade], CONCRETE[3 + shade], CONCRETE[1 + shade]], 180)
    d.line([(0, 0), (T - 1, 0)], fill=CONCRETE[3 + shade])
    d.line([(0, 0), (0, T - 1)], fill=CONCRETE[3 + shade])
    d.line([(0, T - 1), (T - 1, T - 1)], fill=CONCRETE[0])
    d.line([(T - 1, 0), (T - 1, T - 1)], fill=CONCRETE[0])
    if cracked:
        x, y = 6, 3
        for _ in range(16):
            d.point((x, y), fill=CONCRETE[0])
            x += rng.choice([0, 1, 1])
            y += rng.choice([1, 1, 2])
            if y >= T - 2:
                break
    return tile


def small_tiles():
    tile = new_tile()
    d = ImageDraw.Draw(tile)
    for y in range(0, T, 8):
        for x in range(0, T, 8):
            c = STEEL[2] if (x // 8 + y // 8) % 2 == 0 else STEEL[1]
            d.rectangle([x, y, x + 7, y + 7], fill=c)
            d.line([(x, y), (x + 6, y)], fill=STEEL[3])
    noise(tile, [STEEL[0]], 20)
    return tile


def drain():
    tile = steel_plate(rivets=False)
    d = ImageDraw.Draw(tile)
    d.ellipse([9, 9, 22, 22], fill=STEEL[0], outline=STEEL[4])
    for x in range(11, 21, 3):
        d.line([(x, 11), (x, 20)], fill=INK)
    return tile


def hazard():
    tile = steel_plate(rivets=False)
    px = tile.load()
    for y in range(T):
        for x in range(T):
            if 10 <= y <= 21:
                px[x, y] = (RED[2] if ((x + y) // 4) % 2 == 0 else CREAM) + (255,)
    d = ImageDraw.Draw(tile)
    d.line([(0, 9), (T - 1, 9)], fill=INK)
    d.line([(0, 22), (T - 1, 22)], fill=INK)
    noise(tile, [STEEL[1]], 40, (0, 10, T, 22))  # worn paint
    return tile


def decal(kind):
    tile = new_tile()
    d = ImageDraw.Draw(tile)
    if kind == 'pool':
        d.ellipse([5, 8, 27, 25], fill=BLOOD[1])
        d.ellipse([9, 10, 22, 21], fill=BLOOD[2])
        d.ellipse([20, 4, 26, 9], fill=BLOOD[1])
        d.point((14, 13), fill=RED[1])
    elif kind == 'smear':
        for i in range(22):
            x, y = 4 + i, 18 + int(3 * ((i % 7) - 3) / 3)
            d.line([(x, y - 2), (x, y + 2)], fill=BLOOD[1 + (i % 2)])
        d.ellipse([22, 14, 29, 22], fill=BLOOD[2])
    elif kind == 'papers':
        for x0, y0, a in [(5, 6, 0), (15, 14, 1), (9, 20, 2)]:
            d.polygon([(x0, y0), (x0 + 9, y0 + a), (x0 + 8, y0 + 10 + a), (x0 - 1, y0 + 9)], fill=CREAM, outline=STEEL[4])
            for k in range(3):
                d.line([(x0 + 1, y0 + 3 + 2 * k), (x0 + 6, y0 + 3 + 2 * k + a // 2)], fill=STEEL[3])
    elif kind == 'debris':
        for _ in range(14):
            x, y = rng.randrange(3, 28), rng.randrange(3, 28)
            d.rectangle([x, y, x + rng.randrange(1, 3), y + rng.randrange(1, 3)], fill=rng.choice(CONCRETE[1:4]))
            d.point((x, y + 3), fill=CONCRETE[0])
    elif kind == 'cables':
        for off, c in [(0, INK), (3, RED[0]), (6, STEEL[1])]:
            pts = [(0, 12 + off), (8, 14 + off), (16, 11 + off), (24, 15 + off), (31, 13 + off)]
            d.line(pts, fill=c, width=2)
    elif kind == 'arrow':
        d.polygon([(6, 12), (18, 12), (18, 7), (27, 16), (18, 25), (18, 20), (6, 20)], fill=CREAM)
        noise(tile, [(0, 0, 0)], 0)
    elif kind == 'stain':
        d.ellipse([4, 6, 26, 26], fill=(20, 22, 24, 110))
        d.ellipse([10, 10, 20, 20], fill=(14, 16, 18, 140))
    elif kind == 'lightstrip':
        d.rectangle([2, 14, 29, 17], fill=RED[1])
        d.line([(3, 15), (28, 15)], fill=RED[3])
    return tile


def wall_top(edge=False):
    tile = new_tile()
    d = ImageDraw.Draw(tile)
    d.rectangle([0, 0, T - 1, T - 1], fill=WALL[0])
    noise(tile, [INK, WALL[1]], 50)
    if edge:
        d.line([(0, T - 2), (T - 1, T - 2)], fill=WALL[3])
        d.line([(0, T - 1), (T - 1, T - 1)], fill=WALL[4])
    return tile


def wall_face(feature=None):
    tile = new_tile()
    d = ImageDraw.Draw(tile)
    d.rectangle([0, 0, T - 1, T - 1], fill=WALL[4])                 # pale upper wall
    noise(tile, [WALL[3], WALL[5]], 45, (0, 0, T, 17))
    d.rectangle([0, 0, T - 1, 2], fill=WALL[2])                     # cap
    d.line([(0, 3), (T - 1, 3)], fill=WALL[5])
    d.rectangle([0, 17, T - 1, T - 1], fill=WALL[1])                # dark wainscot
    noise(tile, [WALL[0], WALL[2]], 30, (0, 19, T, T - 3))
    d.line([(0, 16), (T - 1, 16)], fill=RED[1])                     # red dado stripe
    d.line([(0, 17), (T - 1, 17)], fill=RED[2])
    for x in range(0, T, 16):
        d.line([(x, 19), (x, T - 4)], fill=WALL[0])
    d.rectangle([0, T - 3, T - 1, T - 1], fill=WALL[0])             # skirting
    if feature == 'lamp':
        d.rectangle([12, 9, 19, 15], fill=INK)
        d.rectangle([13, 10, 18, 14], fill=RED[2])
        d.line([(14, 11), (16, 11)], fill=RED[3])
    elif feature == 'vent':
        d.rectangle([7, 10, 24, 24], fill=STEEL[0], outline=STEEL[3])
        for y in range(12, 24, 3):
            d.line([(9, y), (22, y)], fill=INK)
    elif feature == 'sign':
        # A sector plate: red header bar and two blocky glyphs.
        d.rectangle([7, 5, 24, 14], fill=CREAM, outline=WALL[0])
        d.rectangle([8, 6, 23, 7], fill=RED[2])
        d.rectangle([10, 9, 14, 12], outline=INK)
        d.line([(12, 9), (12, 12)], fill=INK)
        d.rectangle([17, 9, 21, 12], outline=INK)
        d.line([(17, 10), (21, 10)], fill=INK)
    elif feature == 'pipes':
        for y, c in [(9, STEEL[4]), (15, STEEL[3]), (21, RED[0])]:
            d.rectangle([0, y, T - 1, y + 3], fill=c)
            d.line([(0, y), (T - 1, y)], fill=STEEL[5])
            d.line([(0, y + 3), (T - 1, y + 3)], fill=INK)
        d.rectangle([20, 7, 23, 26], fill=STEEL[2], outline=INK)
    elif feature == 'screen':
        d.rectangle([6, 8, 25, 22], fill=INK)
        d.rectangle([7, 9, 24, 21], fill=CYAN[0])
        for y in range(10, 21, 2):
            d.line([(8, y), (8 + rng.randrange(6, 16), y)], fill=CYAN[2])
    return tile


def prop(kind):
    tile = new_tile()
    d = ImageDraw.Draw(tile)
    if kind == 'locker':
        d.rectangle([4, 1, 27, 30], fill=STEEL[2], outline=INK)
        d.line([(15, 2), (15, 29)], fill=INK)
        for x in (6, 17):
            for y in range(4, 10, 2):
                d.line([(x, y), (x + 7, y)], fill=STEEL[0])
        d.point((13, 16), fill=STEEL[5])
        d.point((18, 16), fill=STEEL[5])
        d.line([(5, 2), (26, 2)], fill=STEEL[4])
    elif kind == 'crate':
        d.rectangle([3, 3, 28, 28], fill=CONCRETE[3], outline=INK)
        bevel(d, (4, 4, 27, 27), CONCRETE[4], CONCRETE[1])
        d.line([(4, 4), (27, 27)], fill=CONCRETE[1], width=2)
        d.rectangle([11, 12, 20, 18], fill=CREAM)
        d.line([(12, 15), (19, 15)], fill=RED[1])
    elif kind == 'barrel':
        d.ellipse([5, 5, 26, 26], fill=RED[1], outline=INK)
        d.ellipse([8, 8, 23, 23], fill=RED[0], outline=RED[2])
        d.ellipse([13, 13, 18, 18], fill=INK)
        d.arc([6, 6, 25, 25], 200, 260, fill=RED[3])
    elif kind in ('terminal', 'alarm'):
        d.rectangle([2, 4, 29, 27], fill=STEEL[1], outline=INK)
        screen = CYAN if kind == 'terminal' else [RED[0], RED[1], RED[2], RED[3]]
        d.rectangle([5, 7, 26, 18], fill=INK)
        d.rectangle([6, 8, 25, 17], fill=screen[0])
        for y in range(9, 17, 2):
            d.line([(7, y), (7 + rng.randrange(5, 17), y)], fill=screen[2])
        d.point((24, 9), fill=screen[3])
        for x in range(5, 27, 3):
            d.rectangle([x, 21, x + 1, 23], fill=STEEL[3])
    elif kind == 'desk':
        d.rectangle([1, 8, 30, 23], fill=CONCRETE[2], outline=INK)
        d.line([(2, 9), (29, 9)], fill=CONCRETE[4])
        d.rectangle([5, 11, 13, 17], fill=CREAM)
        d.rectangle([18, 11, 26, 19], fill=STEEL[1], outline=INK)
        d.rectangle([19, 12, 25, 16], fill=CYAN[1])
    elif kind == 'stretcher':
        d.rectangle([3, 9, 28, 22], fill=STEEL[4], outline=INK)
        d.rectangle([5, 10, 26, 21], fill=CREAM)
        d.ellipse([12, 11, 24, 20], fill=BLOOD[2])
        d.ellipse([15, 13, 21, 18], fill=BLOOD[1])
    elif kind == 'shelf':
        d.rectangle([2, 3, 29, 28], fill=STEEL[1], outline=INK)
        for y in (9, 16, 23):
            d.line([(3, y), (28, y)], fill=STEEL[4])
        for x0, y0, c in [(5, 5, CREAM), (12, 5, RED[1]), (6, 12, STEEL[3]), (16, 12, CREAM), (8, 19, CYAN[1])]:
            d.rectangle([x0, y0, x0 + 5, y0 + 3], fill=c)
    return tile


# (column, row): (tile image, name, solid, material) - material: Stone, Metall or None
LAYOUT = {
    (0, 0): (steel_plate(), 'SteelPlate', 0, 'Metall'),
    (1, 0): (steel_plate(shade=1), 'SteelPlateLight', 0, 'Metall'),
    (2, 0): (grate(), 'Grate', 0, 'Metall'),
    (3, 0): (concrete(), 'Concrete', 0, 'Stone'),
    (4, 0): (concrete(cracked=True), 'ConcreteCracked', 0, 'Stone'),
    (5, 0): (small_tiles(), 'SmallTiles', 0, 'Stone'),
    (6, 0): (drain(), 'Drain', 0, 'Metall'),
    (7, 0): (hazard(), 'HazardStripe', 0, 'Metall'),
    (0, 1): (decal('pool'), 'BloodPool', 0, None),
    (1, 1): (decal('smear'), 'BloodSmear', 0, None),
    (2, 1): (decal('papers'), 'Papers', 0, None),
    (3, 1): (decal('debris'), 'Debris', 0, None),
    (4, 1): (decal('cables'), 'Cables', 0, None),
    (5, 1): (decal('arrow'), 'FloorArrow', 0, None),
    (6, 1): (decal('stain'), 'Stain', 0, None),
    (7, 1): (decal('lightstrip'), 'RedLightStrip', 0, None),
    (0, 2): (wall_top(), 'WallTop', 1, 'Stone'),
    (1, 2): (wall_top(edge=True), 'WallTopEdge', 1, 'Stone'),
    (2, 2): (wall_face(), 'WallFace', 1, 'Metall'),
    (3, 2): (wall_face('lamp'), 'WallFaceLamp', 1, 'Metall'),
    (4, 2): (wall_face('vent'), 'WallFaceVent', 1, 'Metall'),
    (5, 2): (wall_face('sign'), 'WallFaceSign', 1, 'Metall'),
    (6, 2): (wall_face('pipes'), 'WallFacePipes', 1, 'Metall'),
    (7, 2): (wall_face('screen'), 'WallFaceScreen', 1, 'Metall'),
    (0, 3): (prop('locker'), 'Locker', 1, 'Metall'),
    (1, 3): (prop('crate'), 'Crate', 1, 'Wood'),
    (2, 3): (prop('barrel'), 'Barrel', 1, 'Metall'),
    (3, 3): (prop('terminal'), 'Terminal', 1, 'Metall'),
    (4, 3): (prop('alarm'), 'AlarmTerminal', 1, 'Metall'),
    (5, 3): (prop('desk'), 'Desk', 1, 'Wood'),
    (6, 3): (prop('stretcher'), 'Stretcher', 1, 'Metall'),
    (7, 3): (prop('shelf'), 'Shelf', 1, 'Metall'),
}


def main():
    out_dir = os.path.join(ROOT, 'Assets', 'Tilemaps', 'Facility')
    os.makedirs(out_dir, exist_ok=True)
    sheet = Image.new('RGBA', (8 * T, 8 * T), (0, 0, 0, 0))
    for (column, row), (tile, _, _, _) in LAYOUT.items():
        sheet.alpha_composite(tile, (column * T, row * T))
    sheet.save(os.path.join(out_dir, 'FacilityTiles.png'))

    lines = ['|id|row|name|friction x|friction y|deadly|solid|Material|amount|materials',
             '|FacilityTiles, drawn by tools/generate_facility_tiles.py']
    for (column, row), (_, name, solid, material) in sorted(LAYOUT.items(), key=lambda kv: (kv[0][1], kv[0][0])):
        line = '%d %d %s 0.2 0.2 0 %d' % (column, row, name, solid)
        if material:
            line += ' Material 1 %s' % material
        lines.append(line)
    with open(os.path.join(ROOT, 'nav', 'FacilityTiles.cfg'), 'w', newline='\n') as cfg:
        cfg.write('\n'.join(lines) + '\n')
    print('FacilityTiles: %d tiles' % len(LAYOUT))


if __name__ == '__main__':
    main()
