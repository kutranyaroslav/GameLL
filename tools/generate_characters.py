#!/usr/bin/env python3
"""Draws the demo characters as 8-direction sprite sheets in a low-poly,
flat-shaded style: each body part is a small box (a prism between two joints),
lit from one direction with a few hard tones, then reduced to crisp pixels
with an ink outline - the look of late-90s console 3D seen from above.

    Operative   the player: a pale-haired android in a long olive greatcoat,
                red armband, sidearm.
    Corrupted   enemy: an android of the same make, uniform faded, overgrown
                by red flesh over the head and one arm; jerky, hunched.
    Husk        heavy enemy: a big masked guard unit with two red lenses and a
                ruptured chest; slow and stomping.

Each character is posed per frame (two-bone IK for arms and legs), projected
with a 3/4 top-down camera and drawn into one PNG per animation under
GameLL/Assets/Sprites/Facility/<Name>/ (columns = frames, rows = the eight
directions the engine expects: E, SE, S, SW, W, NW, N, NE). Also writes
GameLL/Assets/SpriteSheets/<Name>.sheet and the textures.cfg entries between
the |Facility| markers.

Deterministic; edit and re-run to change the art.

    python3 tools/generate_characters.py
"""
import math
import os

import numpy as np
from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'GameLL')
FRAME = 96          # frame size in pixels
SS = 4              # supersampling factor
GROUND = (48, 82)   # where the feet stand inside a frame
TILT = 0.55         # how much the ground plane is squashed by the 3/4 camera
DIRECTIONS = 8      # engine row r faces r * 45 degrees clockwise from east

INK = (12, 12, 14)
VIEW = None         # set below: direction towards the camera, in ground space
LIGHT = None        # direction towards the light, in ground space


# ---------------------------------------------------------------- vector maths
def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a, k):
    return (a[0] * k, a[1] * k, a[2] * k)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def length(a):
    return math.sqrt(dot(a, a))


def norm(a):
    n = length(a) or 1.0
    return (a[0] / n, a[1] / n, a[2] / n)


def lerp(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def ease(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3 - 2 * t)


def shade(color, k):
    return tuple(max(0, min(255, int(round(c * k)))) for c in color)


VIEW = norm((0.0, 1.0, TILT))
LIGHT = norm((-0.55, 0.45, 0.75))


def ik(root, target, upper, lower, pole):
    """Middle joint of a two-bone chain from root to target, bent towards pole."""
    axis = sub(target, root)
    dist = length(axis)
    reach = upper + lower - 0.01
    if dist > reach:
        target = add(root, mul(norm(axis), reach))
        axis = sub(target, root)
        dist = reach
    axis_n = norm(axis)
    a = (upper * upper - lower * lower + dist * dist) / (2 * dist) if dist > 1e-6 else 0
    h = math.sqrt(max(0.0, upper * upper - a * a))
    bend = sub(pole, mul(axis_n, dot(pole, axis_n)))
    bend = norm(bend) if length(bend) > 1e-6 else (0, 0, 1)
    return add(add(root, mul(axis_n, a)), mul(bend, h)), target


# ---------------------------------------------------------------- the camera
class View:
    """Maps a character's local space (forward, right, up) to frame pixels."""

    def __init__(self, direction, fall=0.0, fall_dir=-1, slide=0.0):
        angle = direction * math.pi / 4
        self.forward = (math.cos(angle), math.sin(angle))
        self.right = (-math.sin(angle), math.cos(angle))
        self.theta = fall * math.pi / 2 * 0.97  # 0 standing .. lying (rotation about the feet)
        self.fall_dir = fall_dir                 # -1 backwards, +1 forwards
        self.slide = slide                       # keeps a lying body inside the frame

    def _rotate(self, f, u):
        if not self.theta:
            return f, u
        c, s = math.cos(self.theta), math.sin(self.theta)
        return f * c + self.fall_dir * u * s, -self.fall_dir * f * s + u * c

    def ground(self, p):
        f, s, u = p
        f, u = self._rotate(f, u)
        u = max(u, 0.4)
        f += self.slide
        return (f * self.forward[0] + s * self.right[0], f * self.forward[1] + s * self.right[1], u)

    def direction(self, d):
        f, s, u = d
        f, u = self._rotate(f, u)
        return (f * self.forward[0] + s * self.right[0], f * self.forward[1] + s * self.right[1], u)

    def screen(self, p):
        x, y, u = self.ground(p)
        return ((GROUND[0] + x) * SS, (GROUND[1] + y * TILT - u) * SS)

    def depth(self, p):
        return dot(self.ground(p), VIEW)


# ---------------------------------------------------------------- the renderer
TONES = (0.52, 0.74, 0.93, 1.1)


def tone(color, k):
    if k < 0.18:
        return shade(color, TONES[0])
    if k < 0.5:
        return shade(color, TONES[1])
    if k < 0.8:
        return shade(color, TONES[2])
    return shade(color, TONES[3])


class Canvas:
    def __init__(self, view):
        self.view = view
        self.items = []      # (depth, draw function)
        self.palette = set()

    def face(self, points, normal, color, bias=0.0, flat=False):
        n = norm(self.view.direction(normal))
        if dot(n, VIEW) <= 0.02:
            return
        col = color if flat else tone(color, max(0.0, dot(n, LIGHT)))
        self.palette.add(col)
        pts = [self.view.screen(p) for p in points]
        centre = (sum(p[0] for p in points) / len(points), sum(p[1] for p in points) / len(points),
                  sum(p[2] for p in points) / len(points))
        depth = self.view.depth(centre) + bias
        self.items.append((depth, lambda d: d.polygon(pts, fill=col)))

    def prism(self, a, b, wa, da, wb, db, color, side=(0, 1, 0), bias=0.0, caps=(True, True)):
        """A box from joint a to joint b: width along side, depth across it."""
        axis = norm(sub(b, a))
        s = sub(side, mul(axis, dot(side, axis)))
        if length(s) < 1e-4:
            s = sub((1, 0, 0), mul(axis, axis[0]))
        s = norm(s)
        f = norm(cross(s, axis))
        signs = ((1, 1), (1, -1), (-1, -1), (-1, 1))
        ca = [add(a, add(mul(s, sx * wa / 2), mul(f, sf * da / 2))) for sx, sf in signs]
        cb = [add(b, add(mul(s, sx * wb / 2), mul(f, sf * db / 2))) for sx, sf in signs]
        for i in range(4):
            j = (i + 1) % 4
            sx = (signs[i][0] + signs[j][0]) / 2
            sf = (signs[i][1] + signs[j][1]) / 2
            normal = add(mul(s, sx), mul(f, sf))
            self.face([ca[i], ca[j], cb[j], cb[i]], normal, color, bias)
        if caps[0]:
            self.face(ca, mul(axis, -1), color, bias)
        if caps[1]:
            self.face(cb, axis, color, bias)
        return s, f

    def dot_on(self, p, radius, color, bias=0.3, glow=None):
        """A small round detail (eye, lens, flash) at a point."""
        pc = self.view.screen(p)
        r = radius * SS
        depth = self.view.depth(p) + bias
        self.palette.add(color)
        if glow:
            self.palette.add(glow)

        def draw(d):
            if glow:
                d.ellipse([pc[0] - r * 1.9, pc[1] - r * 1.9, pc[0] + r * 1.9, pc[1] + r * 1.9], fill=glow)
            d.ellipse([pc[0] - r, pc[1] - r, pc[0] + r, pc[1] + r], fill=color)

        self.items.append((depth, draw))

    def pool(self, centre, rx, ry, color):
        pc = self.view.screen(centre)
        self.palette.add(color)
        self.items.append((-1e9, lambda d: d.ellipse(
            [pc[0] - rx * SS, pc[1] - ry * SS, pc[0] + rx * SS, pc[1] + ry * SS], fill=color)))

    def render(self):
        big = Image.new('RGBA', (FRAME * SS, FRAME * SS), (0, 0, 0, 0))
        d = ImageDraw.Draw(big)
        for _, draw in sorted(self.items, key=lambda item: item[0]):
            draw(d)
        small = np.asarray(big.resize((FRAME, FRAME), Image.BOX)).astype(np.float32)
        return crisp(small, sorted(self.palette))


def crisp(rgba, palette):
    """Hard alpha, colours snapped to the frame's palette, and an ink outline."""
    alpha = rgba[..., 3]
    solid = alpha >= 110
    rgb = rgba[..., :3] * (255.0 / np.maximum(alpha, 1.0))[..., None]
    out = np.zeros(rgba.shape, dtype=np.uint8)
    if solid.any():
        pal = np.array(palette, dtype=np.float32)
        pixels = rgb[solid]
        nearest = np.argmin(((pixels[:, None, :] - pal[None, :, :]) ** 2).sum(axis=2), axis=1)
        out[solid, :3] = pal[nearest].astype(np.uint8)
        out[solid, 3] = 255
    edge = np.zeros_like(solid)
    edge[1:, :] |= solid[:-1, :]
    edge[:-1, :] |= solid[1:, :]
    edge[:, 1:] |= solid[:, :-1]
    edge[:, :-1] |= solid[:, 1:]
    edge &= ~solid
    out[edge] = INK + (255,)
    return Image.fromarray(out, 'RGBA')


# ---------------------------------------------------------------- characters
OPERATIVE = {
    'name': 'Operative', 'style': 'operative',
    'hip': 29.0, 'shoulder': 46.5, 'neck': 49.0,
    'head_w': 7.8, 'head_d': 8.2, 'head_h': 7.4,
    'hip_w': 4.3, 'shoulder_w': 7.4, 'chest_d': 6.4,
    'thigh': 14.5, 'shin': 14.5, 'upper_arm': 10.5, 'forearm': 10.5,
    'leg_w': 5.4, 'arm_w': 3.9,
    'coat': (96, 99, 72), 'coat_trim': (60, 62, 46), 'trousers': (44, 44, 42), 'boots': (26, 25, 26),
    'skin': (240, 228, 216), 'hair': (236, 202, 108), 'gloves': (36, 33, 30), 'belt': (66, 48, 34),
    'band': (200, 34, 38), 'band_mark': (236, 230, 214), 'eyes': (40, 60, 80),
    'coat_hem': 12.0,
}

CORRUPTED = {
    'name': 'Corrupted', 'style': 'corrupted',
    'hip': 28.0, 'shoulder': 44.5, 'neck': 47.0,
    'head_w': 7.6, 'head_d': 8.0, 'head_h': 7.4,
    'hip_w': 4.2, 'shoulder_w': 7.2, 'chest_d': 6.2,
    'thigh': 14.0, 'shin': 14.0, 'upper_arm': 10.5, 'forearm': 12.5,
    'leg_w': 5.2, 'arm_w': 3.8,
    'coat': (124, 122, 112), 'coat_trim': (88, 86, 78), 'trousers': (70, 68, 64), 'boots': (34, 32, 32),
    'skin': (178, 170, 160), 'hair': (96, 44, 38), 'gloves': (60, 56, 52), 'belt': (60, 50, 44),
    'flesh': (164, 28, 32), 'eyes': (255, 64, 52), 'eye_glow': (150, 24, 26),
    'coat_hem': 15.0,
}

HUSK = {
    'name': 'Husk', 'style': 'husk',
    'hip': 31.0, 'shoulder': 50.0, 'neck': 52.5,
    'head_w': 8.6, 'head_d': 9.0, 'head_h': 8.6,
    'hip_w': 5.6, 'shoulder_w': 10.4, 'chest_d': 9.0,
    'thigh': 15.5, 'shin': 15.5, 'upper_arm': 11.5, 'forearm': 11.5,
    'leg_w': 7.0, 'arm_w': 5.6,
    'coat': (68, 72, 80), 'coat_trim': (44, 47, 54), 'trousers': (52, 55, 62), 'boots': (20, 20, 22),
    'skin': (60, 60, 62), 'hair': (40, 42, 46), 'gloves': (28, 28, 30), 'belt': (24, 24, 26),
    'mask': (196, 188, 164), 'flesh': (156, 24, 28), 'eyes': (255, 70, 56), 'eye_glow': (140, 22, 24),
    'coat_hem': 17.0,
}


def base_pose(build):
    hip = build['hip']
    return {
        'pelvis': (0.0, 0.0, hip),
        'lean': 0.0,           # chest forward offset
        'twist': 0.0,          # chest turn (radians)
        'head': (0.0, 0.0),    # head offset: forward, down
        'tilt': 0.0,           # head roll to the side
        'lfoot': (0.0, -4.0, 0.0),
        'rfoot': (0.0, 4.0, 0.0),
        'lhand': (1.0, -9.0, hip - 4),
        'rhand': (1.0, 9.0, hip - 4),
        'gun': None,           # None, 'aim', 'low', 'reload'
        'gun_kick': 0.0,
        'pipe': None,          # melee club angle, or None
        'fall': 0.0,
        'fall_dir': -1,
        'slide': 0.0,
        'flash': 0.0,
        'blood': 0.0,
    }


def draw_character(build, pose, direction):
    view = View(direction, pose['fall'], pose['fall_dir'], pose['slide'])
    c = Canvas(view)
    style = build['style']

    pelvis = pose['pelvis']
    lean = pose['lean']
    twist = pose['twist']
    side = (-math.sin(twist), math.cos(twist), 0.0)      # the chest's right, turned by twist
    chest = (pelvis[0] + lean, pelvis[1], pelvis[2] + (build['shoulder'] - build['hip']) - abs(lean) * 0.25)
    sw, hw = build['shoulder_w'], build['hip_w']
    lsho = add(chest, mul(side, -sw))
    rsho = add(chest, mul(side, sw))
    lhip = (pelvis[0], pelvis[1] - hw, pelvis[2])
    rhip = (pelvis[0], pelvis[1] + hw, pelvis[2])
    neck_base = add(chest, (lean * 0.15, 0, 0.6))
    neck_top = (neck_base[0] + lean * 0.2 + pose['head'][0], neck_base[1] + pose['tilt'] * 2,
                neck_base[2] + (build['neck'] - build['shoulder']) - pose['head'][1])

    # Legs: thigh, shin, boot, foot.
    for sgn, hip, key in ((-1, lhip, 'lfoot'), (1, rhip, 'rfoot')):
        knee, foot = ik(hip, pose[key], build['thigh'], build['shin'], (1, sgn * 0.12, 0))
        lw = build['leg_w']
        c.prism(hip, knee, lw * 1.1, lw * 1.15, lw * 0.9, lw * 0.95, build['trousers'])
        shin_top = lerp(knee, foot, 0.42)
        c.prism(knee, shin_top, lw * 0.9, lw * 0.95, lw * 0.82, lw * 0.85, build['trousers'])
        c.prism(shin_top, add(foot, (0, 0, 1.2)), lw * 0.95, lw * 1.0, lw * 0.9, lw * 0.95, build['boots'])
        c.prism(add(foot, (-1.2, 0, 1.0)), add(foot, (3.4, 0, 0.9)), lw * 0.85, 2.2, lw * 0.85, 2.0,
                build['boots'], side=(0, 1, 0))

    # Torso and coat skirt.
    hem_u = build['coat_hem']
    swing = (pose['lfoot'][0] + pose['rfoot'][0]) * 0.18
    hem = (pelvis[0] - 1.0 + swing - lean * 0.2, 0.0, hem_u)
    skirt_top = add(pelvis, (0, 0, 1.5))
    c.prism(skirt_top, hem, hw * 2 + 2.6, build['chest_d'] + 1.0, hw * 2 + 6.5, build['chest_d'] + 3.5,
            build['coat'], caps=(False, True))
    c.prism(skirt_top, add(hem, (0, 0, -0.01)), hw * 2 + 2.8, build['chest_d'] + 1.2, hw * 2 + 6.8,
            build['chest_d'] + 3.8, build['coat_trim'], bias=-0.02, caps=(False, False))
    c.prism(add(pelvis, (0, 0, -1)), chest, hw * 2 + 2.2, build['chest_d'], sw * 2 + 1.0, build['chest_d'] + 0.6,
            build['coat'], side=side)
    belt_u = pelvis[2] + 3.5
    c.prism(add(pelvis, (lean * 0.15, 0, 2.6)), add(pelvis, (lean * 0.2, 0, 4.4)), hw * 2 + 2.6,
            build['chest_d'] + 0.4, hw * 2 + 2.8, build['chest_d'] + 0.4, build['belt'], side=side, bias=0.01)
    # High collar.
    c.prism(add(chest, (0, 0, -0.5)), add(chest, (0.2, 0, 2.6)), sw * 1.05, build['chest_d'] * 0.8,
            sw * 0.9, build['chest_d'] * 0.7, build['coat_trim'], side=side, bias=0.02)
    if style == 'corrupted':
        # Red growth bursting through the left of the chest.
        c.prism(add(lerp(lsho, chest, 0.4), (1.5, 0, -6)), add(lerp(lsho, chest, 0.3), (2.5, 0, 1)),
                4.5, 4.0, 6.5, 5.5, build['flesh'], side=side, bias=0.05)
    if style == 'husk':
        # Ruptured chest plate.
        c.prism(add(chest, (build['chest_d'] * 0.45, 0, -9)), add(chest, (build['chest_d'] * 0.5, 0, -2)),
                6.0, 2.0, 8.0, 2.4, build['flesh'], side=side, bias=0.06)
        for sgn, sho in ((-1, lsho), (1, rsho)):   # pauldrons
            c.prism(add(sho, (0, 0, -1.5)), add(sho, (0, 0, 2.5)), 6.5, 7.5, 6.0, 7.0, build['coat_trim'],
                    side=side, bias=0.1)

    # Arms.
    hands = {}
    for sgn, sho, key in ((-1, lsho, 'lhand'), (1, rsho, 'rhand')):
        elbow, hand = ik(sho, pose[key], build['upper_arm'], build['forearm'], (-0.4, sgn * 0.8, -0.6))
        hands[key] = hand
        aw = build['arm_w']
        bias = 0.25 if pose['gun'] == 'aim' else 0.0
        sleeve = build['coat']
        fore = build['coat']
        if style == 'corrupted' and sgn < 0:
            fore = build['flesh']
        c.prism(sho, elbow, aw * 1.1, aw * 1.1, aw * 0.95, aw, sleeve, side=side, bias=bias)
        c.prism(elbow, hand, aw * 0.95, aw, aw * 0.8, aw * 0.85, fore, side=side, bias=bias)
        hand_end = add(hand, mul(norm(sub(hand, elbow)), 2.4))
        glove = build['gloves'] if not (style == 'corrupted' and sgn < 0) else build['flesh']
        c.prism(hand, hand_end, aw * 0.85, aw * 0.6, aw * 0.75, aw * 0.5, glove, side=side, bias=bias + 0.01)
        if style == 'corrupted' and sgn < 0:
            # Claw: three long red spikes past the hand.
            direction_vec = norm(sub(hand, elbow))
            for k in (-1, 0, 1):
                tip = add(hand_end, add(mul(direction_vec, 4.0), mul(side, k * 1.4)))
                c.prism(hand_end, tip, 1.0, 1.0, 0.3, 0.3, shade(build['flesh'], 0.8), side=side, bias=bias + 0.02)
        if style == 'operative' and sgn < 0:
            band_a, band_b = lerp(sho, elbow, 0.28), lerp(sho, elbow, 0.62)
            c.prism(band_a, band_b, aw * 1.25, aw * 1.25, aw * 1.15, aw * 1.15, build['band'], side=side,
                    bias=bias + 0.01, caps=(False, False))
            c.dot_on(add(lerp(band_a, band_b, 0.5), mul(side, -aw * 0.62)), 0.55, build['band_mark'], bias + 0.02)

    # The sidearm, in the right hand.
    if style == 'operative' and pose['gun']:
        hand = hands['rhand']
        if pose['gun'] == 'aim':
            direction_vec = norm((1.0, -0.12, 0.05 + pose['gun_kick'] * 0.5))
        elif pose['gun'] == 'reload':
            direction_vec = norm((0.6, -0.7, 0.35))
        else:
            direction_vec = norm((0.55, 0.15, -0.85))
        muzzle = add(hand, mul(direction_vec, 6.5))
        c.prism(add(hand, mul(direction_vec, -0.8)), muzzle, 1.6, 2.8, 1.5, 2.4, (40, 42, 46), side=(0, 1, 0),
                bias=0.35)
        if pose['flash'] > 0:
            tip = add(muzzle, mul(direction_vec, 2.6))
            c.dot_on(tip, 1.4 * pose['flash'], (255, 248, 226), 0.5, glow=(255, 196, 110))
    if pose['pipe'] is not None:
        hand = hands['rhand']
        a = pose['pipe']
        tip = add(hand, (math.cos(a) * 12, 0.0, math.sin(a) * 12))
        c.prism(hand, tip, 1.6, 1.6, 1.4, 1.4, (104, 108, 112), bias=0.36)

    # Neck and head.
    c.prism(neck_base, neck_top, 2.8, 2.8, 2.6, 2.6, build['skin'] if style != 'husk' else build['coat_trim'],
            side=side)
    hw_, hd_, hh_ = build['head_w'], build['head_d'], build['head_h']
    head_side = norm((side[0], side[1] + pose['tilt'] * 0.0, 0))
    up = norm((0.0, pose['tilt'] * 0.35, 1.0))
    head_base = add(neck_top, (0.4, 0, -0.5))
    head_top = add(head_base, mul(up, hh_))
    face_forward = (1.0, 0.0, 0.0)
    if style == 'husk':
        c.prism(head_base, head_top, hw_, hd_, hw_ * 0.9, hd_ * 0.9, build['coat'], side=head_side)
        # The mask plate on the front and two lenses.
        plate_a = add(head_base, (hd_ * 0.5, 0, 1.0))
        plate_b = add(head_base, (hd_ * 0.5, 0, hh_ - 1.5))
        c.prism(plate_a, plate_b, hw_ * 0.9, 1.4, hw_ * 0.85, 1.4, build['mask'], side=head_side, bias=0.05)
        for k in (-1, 1):
            c.dot_on(add(head_base, (hd_ * 0.5 + 0.9, k * 1.9, hh_ * 0.55)), 0.95, build['eyes'], 0.4,
                     glow=build['eye_glow'])
        c.prism(add(head_base, (hd_ * 0.5, 0, 0.8)), add(head_base, (hd_ * 0.5 + 2.2, 0, -0.6)), 3.0, 2.2,
                2.4, 2.0, build['coat_trim'], side=head_side, bias=0.06)   # respirator
    else:
        c.prism(head_base, head_top, hw_, hd_, hw_ * 0.95, hd_ * 0.95, build['skin'], side=head_side)
        # Hair: a cap over the top and back, a fringe over the brow, a bob at the back.
        c.prism(add(head_base, (-0.6, 0, hh_ * 0.64)), add(head_top, (-0.4, 0, 0.8)), hw_ + 1.3, hd_ + 1.0,
                hw_ + 1.1, hd_ + 0.6, build['hair'], side=head_side, bias=0.02)
        c.prism(add(head_base, (-hd_ * 0.35, 0, -1.2)), add(head_base, (-hd_ * 0.3, 0, hh_ * 0.6)),
                hw_ + 1.6, hd_ * 0.45, hw_ + 1.2, hd_ * 0.5, build['hair'], side=head_side, bias=0.03)
        for k in (-1, 1):
            c.prism(add(head_base, (hd_ * 0.15, k * (hw_ / 2 + 0.4), -0.8)),
                    add(head_base, (hd_ * 0.15, k * (hw_ / 2 + 0.4), hh_ * 0.7)), 1.4, hd_ * 0.6, 1.2, hd_ * 0.6,
                    build['hair'], side=head_side, bias=0.03)
        if style == 'operative':
            for k in (-1, 1):
                c.dot_on(add(head_base, (hd_ * 0.5 + 0.1, k * 1.8, hh_ * 0.45)), 0.6, build['eyes'], 0.15)
        else:
            # Red flesh swallowing the right half of the face, one glowing eye left.
            c.prism(add(head_base, (hd_ * 0.2, 2.4, hh_ * 0.25)), add(head_top, (hd_ * 0.15, 2.9, 1.8)),
                    hw_ * 0.45, hd_ * 0.85, hw_ * 0.6, hd_ * 0.7, build['flesh'], side=head_side, bias=0.05)
            c.dot_on(add(head_base, (hd_ * 0.5 + 0.2, -1.9, hh_ * 0.45)), 0.8, build['eyes'], 0.3,
                     glow=build['eye_glow'])

    if pose['blood'] > 0:
        r = 9 * pose['blood']
        c.pool((pose['slide'] * 0.4, 0, 0), r * 1.3, r * 0.7, (92, 14, 18))
    return c.render()


# ---------------------------------------------------------------- motion helpers
def walk(pose, t, stride=7.0, lift=4.0, side=0.0, bob=1.5, arm_swing=4.0, swing_arms=True):
    """Leg cycle (and arm counter-swing) at phase t in [0, 1)."""
    a = t * 2 * math.pi
    for name, phase, s0 in (('lfoot', 0.0, -4.0), ('rfoot', math.pi, 4.0)):
        cphase = math.cos(a + phase)
        up = max(0.0, math.sin(a + phase)) * lift
        pose[name] = (cphase * stride * (1 - abs(side)), s0 + cphase * stride * side, up)
    p = pose['pelvis']
    pose['pelvis'] = (p[0], p[1], p[2] - abs(math.sin(a)) * bob)
    if swing_arms:
        for name, phase in (('lhand', math.pi), ('rhand', 0.0)):
            cphase = math.cos(a + phase)
            h = pose[name]
            pose[name] = (h[0] + cphase * arm_swing, h[1], h[2] + abs(cphase) * 0.8)
    return pose


def aim_arms(pose, build, kick=0.0, height=None):
    u = height if height is not None else build['shoulder'] - 3
    pose['rhand'] = (13.0 - kick * 3, 2.0, u + kick * 2.5)
    pose['lhand'] = (11.5 - kick * 3, 0.5, u - 0.8 + kick * 2.0)
    pose['twist'] = 0.25
    pose['gun'] = 'aim'
    pose['gun_kick'] = kick
    return pose


def crouch(pose, build, depth=1.0):
    p = pose['pelvis']
    pose['pelvis'] = (p[0] - 2.0 * depth, p[1], build['hip'] - 11.0 * depth)
    pose['lean'] += 4.0 * depth
    pose['lfoot'] = (pose['lfoot'][0] + 3.0 * depth, -5.0, pose['lfoot'][2])
    pose['rfoot'] = (pose['rfoot'][0] - 3.0 * depth, 5.0, pose['rfoot'][2])
    for name in ('lhand', 'rhand'):
        h = pose[name]
        pose[name] = (h[0] + 2.0 * depth, h[1], h[2] - 9.0 * depth)
    return pose


# ---------------------------------------------------------------- animations
def operative_clips():
    b = OPERATIVE

    def idle(t):
        p = base_pose(b)
        breath = math.sin(t * 2 * math.pi)
        p['pelvis'] = (0, 0, b['hip'] + breath * 0.3)
        p['lean'] = 0.6 + breath * 0.3
        p['rhand'] = (3.0, 8.5, b['hip'] - 3 + breath * 0.4)
        p['lhand'] = (1.0, -9.0, b['hip'] - 3.5 + breath * 0.4)
        p['gun'] = 'low'
        return p

    def idle_look(t):
        p = idle(t)
        p['twist'] = math.sin(t * 2 * math.pi) * 0.35
        p['head'] = (math.sin(t * 2 * math.pi) * 0.6, 0)
        return p

    def run(t):
        p = idle(0)
        p['lean'] = 2.5
        p['rhand'] = (4.0, 8.0, b['hip'] + 1)
        p['lhand'] = (1.0, -8.5, b['hip'] - 1)
        return walk(p, t, stride=8.0, lift=4.5, bob=1.6, arm_swing=4.5)

    def strafe(direction):
        def clip(t):
            return walk(aim_arms(base_pose(b), b), t, stride=5.5, lift=3.5, side=direction, bob=1.0,
                        swing_arms=False)
        return clip

    def aim_walk(t):
        return walk(aim_arms(base_pose(b), b), t, stride=6.0, lift=3.5, bob=1.0, swing_arms=False)

    def targeting_texture(i, frames):
        return aim_arms(base_pose(b), b) if i == 0 else aim_walk((i - 1) / (frames - 1))

    def attack_gun(t):
        kick = [0.0, 1.0, 0.7, 0.4, 0.15, 0.0][int(t * 6) % 6]
        p = aim_arms(base_pose(b), b, kick)
        p['flash'] = 1.0 if int(t * 6) == 1 else 0.0
        return p

    def attack_crouch(t):
        kick = [0.0, 1.0, 0.7, 0.4, 0.15, 0.0][int(t * 6) % 6]
        p = aim_arms(crouch(base_pose(b), b, 1.0), b, kick, height=b['shoulder'] - 14)
        p['flash'] = 1.0 if int(t * 6) == 1 else 0.0
        return p

    def melee(t):
        p = idle(0)
        p['gun'] = None
        if t < 0.35:
            k = ease(t / 0.35)
            p['rhand'] = lerp((3, 8.5, 25), (-2, 9, 48), k)
            p['pipe'] = -1.2 + 3.1 * k
            p['twist'] = 0.4 * k
        elif t < 0.6:
            k = ease((t - 0.35) / 0.25)
            p['rhand'] = lerp((-2, 9, 48), (13, -3, 31), k)
            p['pipe'] = 1.9 - 2.3 * k
            p['twist'] = 0.4 - 0.9 * k
            p['lean'] = 0.6 + 3 * k
        else:
            k = ease((t - 0.6) / 0.4)
            p['rhand'] = lerp((13, -3, 31), (3, 8.5, 25), k)
            p['pipe'] = -0.4 - 0.8 * k
            p['twist'] = -0.5 * (1 - k)
            p['lean'] = 3.6 - 3 * k
        p['lhand'] = (3.0, -8.0, 31)
        return p

    def idle_crouch(t):
        p = crouch(idle(t), b, 1.0)
        p['lean'] += math.sin(t * 2 * math.pi) * 0.3
        return p

    def run_crouch(t):
        return walk(crouch(idle(0), b, 1.0), t, stride=6.0, lift=3.0, bob=0.8, arm_swing=2.5)

    def reload(t):
        p = base_pose(b)
        p['gun'] = 'reload'
        p['rhand'] = (8.0, 2.5, 38)
        if t < 0.3:
            p['lhand'] = lerp((7.0, 0.0, 35), (2.0, -6.0, 28), ease(t / 0.3))
        elif t < 0.65:
            p['lhand'] = lerp((2.0, -6.0, 28), (7.5, 1.5, 35.5), ease((t - 0.3) / 0.35))
        elif t < 0.8:
            p['lhand'] = (7.5, 1.5, 36.5)
        else:
            p['lhand'] = lerp((7.5, 1.5, 36.5), (1.0, -9.0, 26), ease((t - 0.8) / 0.2))
        p['lean'] = 1.5
        p['head'] = (0.8, 0.8)
        return p

    def hurt(t):
        p = idle(0)
        k = math.sin(min(1.0, t * 1.25) * math.pi)
        p['fall'] = 0.12 * k
        p['lean'] = -2.0 * k
        p['lhand'] = (-1.0, -10.5, 32 + 5 * k)
        p['rhand'] = (-1.0, 10.5, 32 + 5 * k)
        p['head'] = (-1.0 * k, -0.5 * k)
        return p

    def dying(t):
        p = idle(0)
        p['gun'] = None
        k = ease(min(1.0, t * 1.35))
        p['fall'] = k
        p['fall_dir'] = -1
        p['slide'] = 27 * k
        p['lhand'] = lerp((1.0, -9.0, 26), (-4.0, -13.0, 46), k)
        p['rhand'] = lerp((3.0, 8.5, 26), (-2.0, 14.0, 42), k)
        p['lfoot'] = lerp((0, -4, 0), (2, -6, 0), k)
        p['rfoot'] = lerp((0, 4, 0), (-3, 7, 3), k)
        p['blood'] = max(0.0, (t - 0.55) / 0.45)
        return p

    return [
        # texture, frames, clips [(clip, start, end, frame time, loop)], event states, pose function
        ('Idle', 8, [('Idle', 0, 7, 0.16, 1)], [0], idle),
        ('IdleLook', 12, [], [0], idle_look),
        ('Run', 10, [('Run', 0, 9, 0.065, 1)], [8, 1], run),
        ('StrafeLeft', 10, [('Strafe_Left', 0, 9, 0.075, 1)], [15], strafe(-1)),
        ('StrafeRight', 10, [('Strafe_Right', 0, 9, 0.075, 1)], [16], strafe(1)),
        ('Targeting', 11, [('Targeting', 0, 0, 0.2, 1), ('Targeting_Run', 1, 10, 0.075, 1)], [20, 21],
         targeting_texture),
        ('AttackGun', 6, [('Attack_Gun', 0, 5, 0.04, 0)], [2], attack_gun),
        ('AttackCrouch', 6, [('Attack_Crouch', 0, 5, 0.05, 0)], [4], attack_crouch),
        ('AttackMelee', 8, [('Attack_Melee', 0, 7, 0.05, 0)], [3], melee),
        ('IdleCrouch', 6, [('Idle_Crouch', 0, 5, 0.2, 1)], [10], idle_crouch),
        ('RunCrouch', 10, [('Run_Crouch', 0, 9, 0.08, 1)], [9], run_crouch),
        ('Reload', 12, [('Reload', 0, 11, 0.08, 0)], [18], reload),
        ('Hurt', 5, [('Hurt', 0, 4, 0.06, 0)], [5], hurt),
        ('Dying', 12, [('Dying', 0, 11, 0.09, 0)], [6], dying),
    ]


def corrupted_clips():
    b = CORRUPTED

    def hunch(p, sway=0.0):
        p['lean'] = 4.5 + sway
        p['head'] = (1.5, 2.0)
        p['tilt'] = 0.8
        p['pelvis'] = (p['pelvis'][0], p['pelvis'][1], b['hip'] - 1.5)
        return p

    def jerk(t, amount):
        """A twitch: a sharp spike once per cycle."""
        x = (t * 3.0) % 1.0
        return amount * math.exp(-((x - 0.15) ** 2) / 0.004)

    def idle(t):
        s = math.sin(t * 2 * math.pi)
        p = hunch(base_pose(b), s * 0.8)
        p['lhand'] = (5.0 + s, -8.0, 18 + s)
        p['rhand'] = (2.0 - s, 9.0, 23 - s * 0.8)
        p['twist'] = s * 0.15 + jerk(t, 0.35)
        p['tilt'] = 0.8 + jerk(t, 0.9)
        p['lfoot'] = (1.5, -5.0, 0)
        p['rfoot'] = (-2.0, 4.5, 0)
        return p

    def shamble(t):
        a = t * 2 * math.pi
        p = hunch(base_pose(b), 0.5)
        p['lhand'] = (9.0 + math.sin(a) * 2.0, -8.0, 24 + math.cos(a) * 1.5)   # the claw hangs forward
        p['rhand'] = (2.0 - math.sin(a) * 2.5, 9.0, 24)
        p['twist'] = math.sin(a) * 0.25
        p['tilt'] = 0.8 + math.sin(a * 2) * 0.3
        p = walk(p, t, stride=6.0, lift=2.2, bob=2.0, swing_arms=False)
        rf = p['rfoot']
        p['rfoot'] = (rf[0], rf[1], rf[2] * 0.3)      # one foot drags
        return p

    def attack(t):
        p = hunch(base_pose(b))
        p['rhand'] = (2.0, 9.0, 23)
        if t < 0.4:
            k = ease(t / 0.4)
            p['lhand'] = lerp((5, -8, 20), (-3, -10, 52), k)
            p['lean'] = 4.5 - 5 * k
            p['twist'] = -0.5 * k
        elif t < 0.62:
            k = ease((t - 0.4) / 0.22)
            p['lhand'] = lerp((-3, -10, 52), (20, 0, 26), k)
            p['lean'] = -0.5 + 9.5 * k
            p['twist'] = -0.5 + 1.0 * k
            p['pelvis'] = (3 * k, 0, b['hip'] - 1.5)
            p['lfoot'] = (6 * k, -5, 0)
        else:
            k = ease((t - 0.62) / 0.38)
            p['lhand'] = lerp((20, 0, 26), (5, -8, 20), k)
            p['lean'] = 9 - 4.5 * k
            p['twist'] = 0.5 * (1 - k)
            p['pelvis'] = (3 * (1 - k), 0, b['hip'] - 1.5)
            p['lfoot'] = (6 * (1 - k), -5, 0)
        return p

    def taunt(t):
        p = hunch(base_pose(b))
        k = math.sin(t * math.pi)
        p['lean'] = 4.5 - 7 * k
        p['head'] = (1.5 - 3 * k, 2.0 - 4 * k)
        p['tilt'] = 0.8 - 1.6 * k + jerk(t, 0.6)
        p['lhand'] = lerp((5, -8, 20), (2, -14, 50), k)
        p['rhand'] = lerp((2, 9, 23), (3, 13, 44), k)
        return p

    def hurt(t):
        p = idle(0)
        k = math.sin(min(1.0, t * 1.25) * math.pi)
        p['fall'] = 0.14 * k
        p['lean'] = 4.5 - 6 * k
        p['tilt'] = 0.8 - 1.4 * k
        return p

    def dying(t):
        p = idle(0)
        k = ease(min(1.0, t * 1.3))
        p['fall'] = k
        p['fall_dir'] = 1
        p['slide'] = -25 * k
        p['lhand'] = lerp((5, -8, 18), (14, -12, 40), k)
        p['rhand'] = lerp((2, 9, 23), (14, 9, 38), k)
        p['blood'] = max(0.0, (t - 0.5) / 0.5) * 1.1
        return p

    def wake_up(t):
        return dying(1.0 - t)

    return [
        ('Idle', 9, [('Idle', 0, 8, 0.12, 1)], [0], idle),
        ('Walk', 12, [('Run', 0, 11, 0.085, 1)], [8, 1], shamble),
        ('Attack', 8, [('Attack_Melee', 0, 7, 0.065, 0)], [3], attack),
        ('Taunt', 10, [('Taunt', 0, 9, 0.1, 0)], [17], taunt),
        ('Hurt', 5, [('Hurt', 0, 4, 0.07, 0)], [5], hurt),
        ('Dying', 12, [('Dying', 0, 11, 0.09, 0)], [6], dying),
        ('WakeUp', 12, [('WakeUp', 0, 11, 0.09, 0)], [19], wake_up),
    ]


def husk_clips():
    b = HUSK

    def stance(p):
        p['lean'] = 2.0
        p['lhand'] = (2.0, -12.5, b['hip'] - 2)
        p['rhand'] = (2.0, 12.5, b['hip'] - 2)
        p['lfoot'] = (0.5, -6.0, 0)
        p['rfoot'] = (-0.5, 6.0, 0)
        return p

    def idle(t):
        p = stance(base_pose(b))
        s = math.sin(t * 2 * math.pi)
        p['pelvis'] = (0, 0, b['hip'] + s * 0.4)
        p['lean'] = 2.0 + s * 0.4
        return p

    def stomp(t):
        a = t * 2 * math.pi
        p = stance(base_pose(b))
        p = walk(p, t, stride=7.5, lift=3.5, bob=2.6, arm_swing=3.0)
        for key, s0 in (('lfoot', -6.0), ('rfoot', 6.0)):
            f = p[key]
            p[key] = (f[0], s0, f[2])
        p['twist'] = math.sin(a) * 0.18
        p['lean'] = 3.0
        return p

    def attack(t):
        p = stance(base_pose(b))
        if t < 0.45:
            k = ease(t / 0.45)
            for key, sgn in (('lhand', -1), ('rhand', 1)):
                p[key] = lerp((2, sgn * 12.5, 29), (1, sgn * 5, 64), k)
            p['lean'] = 2 - 4 * k
        elif t < 0.65:
            k = ease((t - 0.45) / 0.2)
            for key, sgn in (('lhand', -1), ('rhand', 1)):
                p[key] = lerp((1, sgn * 5, 64), (18, sgn * 4, 28), k)
            p['lean'] = -2 + 10 * k
            p['pelvis'] = (2 * k, 0, b['hip'] - 2 * k)
        else:
            k = ease((t - 0.65) / 0.35)
            for key, sgn in (('lhand', -1), ('rhand', 1)):
                p[key] = lerp((18, sgn * 4, 28), (2, sgn * 12.5, 29), k)
            p['lean'] = 8 - 6 * k
            p['pelvis'] = (2 * (1 - k), 0, b['hip'] - 2 * (1 - k))
        return p

    def hurt(t):
        p = idle(0)
        k = math.sin(min(1.0, t * 1.25) * math.pi)
        p['fall'] = 0.08 * k
        p['lean'] = 2 - 3 * k
        return p

    def dying(t):
        p = idle(0)
        k = ease(min(1.0, (t - 0.1) * 1.4)) if t > 0.1 else 0.0
        p['pelvis'] = (0, 0, b['hip'] - 6 * min(1.0, t * 4))    # drops to its knees first
        p['fall'] = k
        p['fall_dir'] = 1
        p['slide'] = -26 * k
        p['blood'] = max(0.0, (t - 0.55) / 0.45) * 1.3
        return p

    return [
        ('Idle', 8, [('Idle', 0, 7, 0.18, 1)], [0], idle),
        ('Walk', 12, [('Run', 0, 11, 0.1, 1)], [8, 1], stomp),
        ('Attack', 8, [('Attack_Melee', 0, 7, 0.09, 0)], [3], attack),
        ('Hurt', 5, [('Hurt', 0, 4, 0.08, 0)], [5], hurt),
        ('Dying', 12, [('Dying', 0, 11, 0.1, 0)], [6], dying),
    ]


# ---------------------------------------------------------------- output
def render_texture(build, frames, pose_for, takes_index):
    sheet = Image.new('RGBA', (FRAME * frames, FRAME * DIRECTIONS), (0, 0, 0, 0))
    for direction in range(DIRECTIONS):
        for i in range(frames):
            pose = pose_for(i, frames) if takes_index else pose_for(i / frames)
            sheet.paste(draw_character(build, pose, direction), (i * FRAME, direction * FRAME))
    return sheet


def write_character(build, clips):
    name = build['name']
    folder = os.path.join(ROOT, 'Assets', 'Sprites', 'Facility', name)
    os.makedirs(folder, exist_ok=True)
    for old in os.listdir(folder):
        if old.endswith('.png'):
            os.remove(os.path.join(folder, old))
    textures, events, animations = [], [], []
    for texture, frames, clip_list, states, pose_for in clips:
        takes_index = pose_for.__code__.co_argcount == 2
        render_texture(build, frames, pose_for, takes_index).save(os.path.join(folder, texture + '.png'),
                                                                  optimize=True)
        texture_name = 'Facility%s%s' % (name, texture)
        textures.append('%s /Assets/Sprites/Facility/%s/%s.png' % (texture_name, name, texture))
        events += ['0 %d %s' % (state, texture_name) for state in states]
        animations += ['5 %s %d %d %g -1 -1 %d' % clip for clip in clip_list]
    lines = ['|EntityEvents,Texture, Size, Scale, AnimationType, |Animation, RenderPart',
             '|Generated by tools/generate_characters.py. Edit the script, not this file.']
    lines += events
    lines += ['2 %d %d' % (FRAME, FRAME), '3 1 1',
              '|Type|Name|StartFrame|LastFrame|FrameTime|FrameActionStart|End|Looping|',
              '4 DirectionRows']
    lines += animations
    lines += ['|Directions are stored in plain row order, with no legacy rotation.',
              'RowShift Targeting_Run 0']
    with open(os.path.join(ROOT, 'Assets', 'SpriteSheets', name + '.sheet'), 'w', newline='\n') as out:
        out.write('\n'.join(lines) + '\n')
    return textures


def update_textures_cfg(entries):
    path = os.path.join(ROOT, 'nav', 'textures.cfg')
    with open(path, encoding='utf-8', newline='') as f:
        text = f.read()
    newline = '\r\n' if '\r\n' in text else '\n'
    block = newline.join(['|Facility|'] + entries + ['|Facility|'])
    start = text.find('|Facility|')
    if start >= 0:
        end = text.find('|Facility|', start + 1) + len('|Facility|')
        text = text[:start] + block + text[end:]
    else:
        if not text.endswith(newline):
            text += newline
        text += block + newline
    with open(path, 'w', encoding='utf-8', newline='') as f:
        f.write(text)


CHARACTERS = [(OPERATIVE, operative_clips), (CORRUPTED, corrupted_clips), (HUSK, husk_clips)]


def main():
    entries = []
    for build, clips in CHARACTERS:
        entries += write_character(build, clips())
    update_textures_cfg(entries)
    print('wrote %d textures for %s' % (len(entries), ', '.join(b['name'] for b, _ in CHARACTERS)))


if __name__ == '__main__':
    main()
