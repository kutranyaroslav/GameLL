#!/usr/bin/env python3
"""Draws the two demo characters as 8-direction pixel-art sprite sheets.

    Operative  the player: a helmeted security operative with a red visor, a long
               dark coat, a red armband and a sidearm.
    Infected   the enemy: a pale facility patient in a stained gown, hunched, with
               glowing red eyes.

Each character is a small 3D puppet (joints in metres-like units, two-bone IK for
arms and legs), posed per animation frame, projected with a 3/4 top-down camera,
drawn at 4x and reduced to crisp pixels with a one-pixel ink outline.

Writes, for each character, one PNG per animation under
GameLL/Assets/Sprites/Facility/<Name>/ (columns = frames, rows = the eight
directions the engine expects: E, SE, S, SW, W, NW, N, NE), plus
GameLL/Assets/SpriteSheets/<Name>.sheet and the texture entries the sheet needs
(printed, and kept in GameLL/nav/textures.cfg between the |Facility| markers).

Deterministic; edit and re-run to change the art.

    python3 tools/generate_characters.py
"""
import math
import os

from PIL import Image, ImageDraw

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'GameLL')
FRAME = 96          # frame size in pixels
SS = 4              # supersampling factor
GROUND = (48, 80)   # where the feet stand inside a frame
TILT = 0.55         # how much the ground plane is squashed by the 3/4 camera

INK = (10, 11, 14)
RED = (226, 64, 56)
RED_DARK = (120, 22, 26)
CREAM = (206, 198, 176)
CREAM_DARK = (150, 142, 124)
BLOOD = (98, 16, 19)

# Engine row order: row r faces r * 45 degrees clockwise from east (screen y points down).
DIRECTIONS = 8


# ---------------------------------------------------------------- small vector maths
def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a, k):
    return (a[0] * k, a[1] * k, a[2] * k)


def length(a):
    return math.sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2])


def norm(a):
    n = length(a) or 1.0
    return (a[0] / n, a[1] / n, a[2] / n)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def lerp(a, b, t):
    return tuple(x + (y - x) * t for x, y in zip(a, b))


def ease(t):
    t = max(0.0, min(1.0, t))
    return t * t * (3 - 2 * t)


def shade(color, k):
    return tuple(max(0, min(255, int(c * k))) for c in color)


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
    # Law of cosines: distance along the axis to the joint, and its offset.
    a = (upper * upper - lower * lower + dist * dist) / (2 * dist) if dist > 1e-6 else 0
    h = math.sqrt(max(0.0, upper * upper - a * a))
    bend = sub(pole, mul(axis_n, dot(pole, axis_n)))
    bend = norm(bend) if length(bend) > 1e-6 else (0, 0, 1)
    return add(add(root, mul(axis_n, a)), mul(bend, h)), target


# ---------------------------------------------------------------- the camera
class View:
    """Maps a character's local space (forward, right, up) to frame pixels."""

    def __init__(self, direction, fall=0.0, fall_dir=-1, slide=(0.0, 0.0)):
        angle = direction * math.pi / 4
        self.forward = (math.cos(angle), math.sin(angle))
        self.right = (-math.sin(angle), math.cos(angle))
        self.fall = fall          # 0 standing .. 1 lying (rotation about the feet)
        self.fall_dir = fall_dir  # -1 backwards, +1 forwards
        self.slide = slide        # extra forward offset so a lying body stays in frame

    def local(self, p):
        f, s, u = p
        if self.fall:
            theta = self.fall * math.pi / 2 * 0.97
            f, u = f * math.cos(theta) + self.fall_dir * u * math.sin(theta), \
                -self.fall_dir * f * math.sin(theta) + u * math.cos(theta)
            u = max(u, 0.6)
        f += self.slide[0]
        return f, s, u

    def ground(self, p):
        f, s, u = self.local(p)
        x = f * self.forward[0] + s * self.right[0]
        y = f * self.forward[1] + s * self.right[1]
        return x, y, u

    def screen(self, p):
        x, y, u = self.ground(p)
        return ((GROUND[0] + x) * SS, (GROUND[1] + y * TILT - u) * SS)

    def depth(self, p):
        x, y, u = self.ground(p)
        return y + u * 0.02

    def screen_dir(self, d):
        """Screen-space direction of a local vector (for visible widths)."""
        a = self.screen((0, 0, 0))
        b = self.screen(d)
        return ((b[0] - a[0]) / SS, (b[1] - a[1]) / SS)


# ---------------------------------------------------------------- drawing primitives
class Canvas:
    def __init__(self):
        self.parts = []   # (depth, draw function)

    def capsule(self, view, a, b, width, color, depth_bias=0.0, light=1.18):
        pa, pb = view.screen(a), view.screen(b)
        depth = (view.depth(a) + view.depth(b)) / 2 + depth_bias
        w = width * SS

        def draw(d):
            d.line([pa, pb], fill=color, width=int(w))
            for p in (pa, pb):
                d.ellipse([p[0] - w / 2, p[1] - w / 2, p[0] + w / 2, p[1] + w / 2], fill=color)
            # A thin highlight on the upper-left edge gives the limb some volume.
            off = w * 0.22
            hl = shade(color, light)
            d.line([(pa[0] - off, pa[1] - off), (pb[0] - off, pb[1] - off)], fill=hl, width=max(1, int(w * 0.3)))

        self.parts.append((depth, draw))

    def ball(self, view, c, radius, color, depth_bias=0.0, detail=None):
        pc = view.screen(c)
        r = radius * SS
        depth = view.depth(c) + depth_bias

        def draw(d):
            d.ellipse([pc[0] - r, pc[1] - r, pc[0] + r, pc[1] + r], fill=color)
            hl = shade(color, 1.2)
            d.ellipse([pc[0] - r * 0.7, pc[1] - r * 0.8, pc[0] + r * 0.1, pc[1] - r * 0.1], fill=hl)
            if detail:
                detail(d, pc, r)

        self.parts.append((depth, draw))

    def polygon(self, view, points, color, depth_bias=0.0, outline=None):
        pts = [view.screen(p) for p in points]
        depth = sum(view.depth(p) for p in points) / len(points) + depth_bias

        def draw(d):
            d.polygon(pts, fill=color, outline=outline)

        self.parts.append((depth, draw))

    def ground_ellipse(self, view, c, rx, ry, color):
        pc = view.screen(c)

        def draw(d):
            d.ellipse([pc[0] - rx * SS, pc[1] - ry * SS, pc[0] + rx * SS, pc[1] + ry * SS], fill=color)

        self.parts.append((-1e9, draw))

    def render(self):
        big = Image.new('RGBA', (FRAME * SS, FRAME * SS), (0, 0, 0, 0))
        d = ImageDraw.Draw(big)
        for _, draw in sorted(self.parts, key=lambda part: part[0]):
            draw(d)
        small = big.resize((FRAME, FRAME), Image.BOX)
        return crisp(small)


def crisp(img):
    """Hard alpha and a one-pixel ink outline, for readable pixel art."""
    px = img.load()
    w, h = img.size
    solid = [[False] * w for _ in range(h)]
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a >= 110:
                k = 255.0 / a
                px[x, y] = (min(255, int(r * k)), min(255, int(g * k)), min(255, int(b * k)), 255)
                solid[y][x] = True
            else:
                px[x, y] = (0, 0, 0, 0)
    for y in range(h):
        for x in range(w):
            if solid[y][x]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < w and 0 <= ny < h and solid[ny][nx]:
                    px[x, y] = INK + (255,)
                    break
    return img


# ---------------------------------------------------------------- poses
def base_pose(build):
    """A neutral standing pose in local space (forward, right, up)."""
    hip = build['hip']
    return {
        'pelvis': (0.0, 0.0, hip),
        'lean': 0.0,           # chest forward offset
        'twist': 0.0,          # chest turn, radians (positive turns the right shoulder back)
        'head': (0.0, 0.0),    # extra head offset (forward, down)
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
        'mouth': 0.0,
    }


def walk(pose, t, stride=7.0, lift=4.0, side=0.0, bob=1.5, arm_swing=4.0, swing_arms=True):
    """Leg cycle (and arm counter-swing) at phase t in [0, 1)."""
    a = t * 2 * math.pi
    for name, phase, s0 in (('lfoot', 0.0, -4.0), ('rfoot', math.pi, 4.0)):
        c = math.cos(a + phase)
        up = max(0.0, math.sin(a + phase)) * lift
        f = c * stride * (1 - abs(side))
        s = s0 + c * stride * side
        pose[name] = (f, s, up)
    pelvis = pose['pelvis']
    pose['pelvis'] = (pelvis[0], pelvis[1], pelvis[2] - abs(math.sin(a)) * bob)
    if swing_arms:
        for name, phase, s0 in (('lhand', math.pi, -9.0), ('rhand', 0.0, 9.0)):
            c = math.cos(a + phase)
            h = pose[name]
            pose[name] = (h[0] + c * arm_swing, h[1], h[2] + abs(c) * 0.8)
    return pose


def aim_arms(pose, build, kick=0.0, height=None):
    u = (height if height is not None else build['shoulder'] - 3)
    pose['rhand'] = (13.0 - kick * 3, 2.0, u + kick * 2.5)
    pose['lhand'] = (11.5 - kick * 3, 0.5, u - 0.8 + kick * 2.0)
    pose['twist'] = 0.25
    pose['gun'] = 'aim'
    pose['gun_kick'] = kick
    return pose


def crouch(pose, build, depth=1.0):
    hip = build['hip']
    p = pose['pelvis']
    pose['pelvis'] = (p[0] - 2.0 * depth, p[1], hip - 11.0 * depth)
    pose['lean'] += 4.0 * depth
    pose['lfoot'] = (pose['lfoot'][0] + 3.0 * depth, -5.0, pose['lfoot'][2])
    pose['rfoot'] = (pose['rfoot'][0] - 3.0 * depth, 5.0, pose['rfoot'][2])
    for name in ('lhand', 'rhand'):
        h = pose[name]
        pose[name] = (h[0] + 2.0 * depth, h[1], h[2] - 9.0 * depth)
    return pose


# ---------------------------------------------------------------- the two characters
OPERATIVE = {
    'name': 'Operative',
    'hip': 27.0, 'shoulder': 45.0, 'neck': 48.0, 'head_r': 6.3,
    'hip_w': 5.0, 'shoulder_w': 8.5, 'chest_d': 6.0,
    'thigh': 13.5, 'shin': 13.5, 'upper_arm': 10.0, 'forearm': 10.0,
    'leg_w': 6.2, 'arm_w': 4.9,
    'coat': (44, 51, 60), 'coat_edge': (70, 80, 92), 'trousers': (30, 33, 39),
    'boots': (18, 19, 23), 'gloves': (24, 25, 29),
    'helmet': CREAM, 'visor': RED, 'armband': RED,
    'coat_hem': 12.0,
}

INFECTED = {
    'name': 'Infected',
    'hip': 26.0, 'shoulder': 42.0, 'neck': 44.5, 'head_r': 5.8,
    'hip_w': 4.6, 'shoulder_w': 7.8, 'chest_d': 5.6,
    'thigh': 13.0, 'shin': 13.0, 'upper_arm': 11.0, 'forearm': 11.0,
    'leg_w': 5.2, 'arm_w': 4.3,
    'skin': (146, 148, 138), 'skin_dark': (104, 108, 100),
    'gown': (176, 170, 150), 'gown_dark': (128, 122, 104),
    'eyes': (255, 70, 60),
    'coat_hem': 15.0,
}


def draw_character(build, pose, direction):
    view = View(direction, pose['fall'], pose['fall_dir'], (pose['slide'], 0.0))
    canvas = Canvas()
    operative = build is OPERATIVE

    pelvis = pose['pelvis']
    lean = pose['lean']
    twist = pose['twist']
    chest = (pelvis[0] + lean, pelvis[1], pelvis[2] + (build['shoulder'] - build['hip']) - abs(lean) * 0.25)
    sw, hw = build['shoulder_w'], build['hip_w']
    cos_t, sin_t = math.cos(twist), math.sin(twist)
    rsho = (chest[0] - sw * sin_t, chest[1] + sw * cos_t, chest[2])
    lsho = (chest[0] + sw * sin_t, chest[1] - sw * cos_t, chest[2])
    lhip = (pelvis[0], pelvis[1] - hw, pelvis[2])
    rhip = (pelvis[0], pelvis[1] + hw, pelvis[2])
    neck = (chest[0] + lean * 0.3 + pose['head'][0], chest[1],
            chest[2] + (build['neck'] - build['shoulder']) - pose['head'][1])
    head = (neck[0] + 0.6, neck[1], neck[2] + build['head_r'] * 0.9)

    # Legs, with knees bending forward.
    for side, hip, foot_key in ((-1, lhip, 'lfoot'), (1, rhip, 'rfoot')):
        foot = pose[foot_key]
        knee, foot = ik(hip, foot, build['thigh'], build['shin'], (1, side * 0.15, 0))
        leg_color = build['trousers'] if operative else build['skin']
        canvas.capsule(view, hip, knee, build['leg_w'], leg_color, side * 0.01)
        canvas.capsule(view, knee, foot, build['leg_w'] * 0.92, leg_color, side * 0.01)
        if operative:
            boot_top = lerp(knee, foot, 0.55)
            canvas.capsule(view, boot_top, foot, build['leg_w'] * 1.02, build['boots'], 0.02)
            canvas.capsule(view, foot, add(foot, (3.0, 0, 0.3)), build['leg_w'] * 0.9, build['boots'], 0.03)
        else:
            canvas.capsule(view, foot, add(foot, (2.6, 0, 0.2)), build['leg_w'] * 0.8, build['skin_dark'], 0.03)

    # Torso: hips-to-shoulders quad plus a spine capsule for depth.
    body_color = build['coat'] if operative else build['gown']
    edge = build['coat_edge'] if operative else build['gown_dark']
    canvas.polygon(view, [lhip, rhip, rsho, lsho], body_color, 0.0)
    canvas.capsule(view, pelvis, chest, build['chest_d'] * 2, body_color, -0.05)
    # Coat (or gown) skirt flaring down to the hem, swinging with the legs.
    hem_u = build['coat_hem']
    swing = (pose['lfoot'][0] + pose['rfoot'][0]) * 0.15
    hem_l = (pelvis[0] - 1.5 + swing, -hw - 2.6, hem_u)
    hem_r = (pelvis[0] - 1.5 + swing, hw + 2.6, hem_u)
    canvas.polygon(view, [lhip, rhip, hem_r, hem_l], shade(body_color, 0.92), 0.05)
    canvas.capsule(view, hem_l, hem_r, 1.4, edge, 0.06, light=1.0)
    if operative:
        # Cream collar and a belt line.
        canvas.capsule(view, lsho, rsho, 2.4, CREAM_DARK, 0.1, light=1.1)
        canvas.capsule(view, lhip, rhip, 1.6, (20, 22, 26), 0.1, light=1.0)
    else:
        # Stains on the gown.
        stain = lerp(lerp(lhip, rsho, 0.55), (chest[0] + 3, 0, chest[2] - 6), 0.4)
        canvas.ball(view, add(stain, (2.5, 0, 0)), 2.2, BLOOD, 0.12)
        canvas.ball(view, add(lerp(rhip, hem_r, 0.5), (2.5, 0, 0)), 1.6, shade(BLOOD, 1.2), 0.12)

    # Arms.
    hands = {}
    for side, sho, hand_key in ((-1, lsho, 'lhand'), (1, rsho, 'rhand')):
        hand = pose[hand_key]
        elbow, hand = ik(sho, hand, build['upper_arm'], build['forearm'], (-0.4, side * 0.8, -0.6))
        hands[hand_key] = hand
        arm_color = build['coat'] if operative else build['skin']
        bias = 0.2 if pose['gun'] == 'aim' else 0.0
        canvas.capsule(view, sho, elbow, build['arm_w'], arm_color, bias)
        canvas.capsule(view, elbow, hand, build['arm_w'] * 0.9, arm_color if not operative else build['coat'], bias)
        if operative and side < 0:
            band = lerp(sho, elbow, 0.45)
            canvas.capsule(view, lerp(sho, elbow, 0.3), band, build['arm_w'] * 1.08, build['armband'], bias + 0.01, light=1.1)
        canvas.ball(view, hand, build['arm_w'] * 0.55,
                    build['gloves'] if operative else build['skin_dark'], bias + 0.02)

    # The sidearm, in the right hand.
    if operative and pose['gun']:
        hand = hands['rhand']
        if pose['gun'] == 'aim':
            direction_vec = norm((1.0, -0.12, 0.05 + pose['gun_kick'] * 0.5))
        elif pose['gun'] == 'reload':
            direction_vec = norm((0.6, -0.7, 0.35))
        else:
            direction_vec = norm((0.55, 0.15, -0.85))
        muzzle = add(hand, mul(direction_vec, 6.5))
        canvas.capsule(view, hand, muzzle, 2.4, (36, 38, 44), 0.3, light=1.4)
        canvas.capsule(view, add(hand, (0, 0, -0.5)), add(hand, (-0.8, 0, -2.8)), 1.8, (28, 29, 34), 0.29)
        if pose['flash'] > 0:
            tip = add(muzzle, mul(direction_vec, 2.5))
            canvas.ball(view, tip, 2.6 * pose['flash'], (255, 214, 140), 0.4)
            canvas.ball(view, tip, 1.3 * pose['flash'], (255, 250, 230), 0.41)
    if pose['pipe'] is not None:
        hand = hands['rhand']
        a = pose['pipe']
        tip = add(hand, (math.cos(a) * 11, 0.0, math.sin(a) * 11))
        canvas.capsule(view, hand, tip, 1.8, (90, 96, 104), 0.31, light=1.3)

    # Head.
    forward_screen = view.screen_dir((1, 0, 0))
    facing_camera = forward_screen[1] > -0.25

    def operative_head(d, pc, r):
        # Visor: a red slit on the side the head faces, if it faces the camera at all.
        if forward_screen[1] > -0.35:
            fx, fy = forward_screen
            cx = pc[0] + fx * r * 0.55
            cy = pc[1] + r * 0.05 + fy * r * 0.25
            half = r * (0.35 + 0.5 * max(0.0, fy) + 0.25 * (1 - abs(fx)))
            d.rectangle([cx - half, cy - r * 0.16, cx + half, cy + r * 0.16], fill=build['visor'])
            d.rectangle([cx - half, cy - r * 0.16, cx + half, cy - r * 0.04], fill=(255, 150, 130))
        d.arc([pc[0] - r, pc[1] - r, pc[0] + r, pc[1] + r], 200, 340, fill=shade(CREAM, 1.12), width=max(1, int(r * 0.2)))

    def infected_head(d, pc, r):
        if facing_camera:
            fx, fy = forward_screen
            for side in (-1, 1):
                ex = pc[0] + fx * r * 0.5 + side * r * 0.32 * (1 - abs(fx) * 0.6)
                ey = pc[1] + r * 0.1 + fy * r * 0.2
                d.ellipse([ex - r * 0.16, ey - r * 0.12, ex + r * 0.16, ey + r * 0.12], fill=build['eyes'])
            if pose['mouth'] > 0:
                mx = pc[0] + fx * r * 0.5
                my = pc[1] + r * 0.5
                d.ellipse([mx - r * 0.22, my - r * 0.15 * pose['mouth'], mx + r * 0.22, my + r * 0.22 * pose['mouth']],
                          fill=(30, 8, 10))
        # Thin dark hair strands on top.
        d.arc([pc[0] - r, pc[1] - r, pc[0] + r, pc[1] + r], 190, 350, fill=(52, 50, 46), width=max(1, int(r * 0.25)))

    if operative:
        canvas.capsule(view, neck, head, 3.2, (24, 25, 29), 0.15)
        canvas.ball(view, head, build['head_r'], build['helmet'], 0.16, operative_head)
    else:
        canvas.capsule(view, neck, head, 2.8, build['skin_dark'], 0.15)
        canvas.ball(view, head, build['head_r'], build['skin'], 0.16, infected_head)

    if pose['blood'] > 0:
        r = 9 * pose['blood']
        canvas.ground_ellipse(view, (pose['slide'] * 0.4, 0, 0), r * 1.3, r * 0.7, BLOOD)
    return canvas.render()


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
            p = aim_arms(base_pose(b), b)
            return walk(p, t, stride=5.5, lift=3.5, side=direction, bob=1.0, swing_arms=False)
        return clip

    def aim(t):
        return aim_arms(base_pose(b), b)

    def aim_walk(t):
        p = aim_arms(base_pose(b), b)
        return walk(p, t, stride=6.0, lift=3.5, bob=1.0, swing_arms=False)

    def targeting_texture(i, frames):
        return aim(0) if i == 0 else aim_walk((i - 1) / (frames - 1))

    def attack_gun(t):
        kick = [0.0, 1.0, 0.7, 0.4, 0.15, 0.0][int(t * 6) % 6]
        p = aim_arms(base_pose(b), b, kick)
        p['flash'] = 1.0 if int(t * 6) == 1 else 0.0
        return p

    def attack_crouch(t):
        kick = [0.0, 1.0, 0.7, 0.4, 0.15, 0.0][int(t * 6) % 6]
        p = crouch(base_pose(b), b, 1.0)
        p = aim_arms(p, b, kick, height=b['shoulder'] - 14)
        p['flash'] = 1.0 if int(t * 6) == 1 else 0.0
        return p

    def melee(t):
        p = idle(0)
        p['gun'] = None
        # Wind up, swing across, recover.
        if t < 0.35:
            k = ease(t / 0.35)
            p['rhand'] = lerp((3, 8.5, 24), (-2, 9, 46), k)
            p['pipe'] = lerp((-1.2,), (1.9,), k)[0]
            p['twist'] = 0.4 * k
        elif t < 0.6:
            k = ease((t - 0.35) / 0.25)
            p['rhand'] = lerp((-2, 9, 46), (13, -3, 30), k)
            p['pipe'] = lerp((1.9,), (-0.4,), k)[0]
            p['twist'] = 0.4 - 0.9 * k
            p['lean'] = 0.6 + 3 * k
        else:
            k = ease((t - 0.6) / 0.4)
            p['rhand'] = lerp((13, -3, 30), (3, 8.5, 24), k)
            p['pipe'] = lerp((-0.4,), (-1.2,), k)[0]
            p['twist'] = -0.5 * (1 - k)
            p['lean'] = 3.6 - 3 * k
        p['lhand'] = (3.0, -8.0, 30)
        return p

    def idle_crouch(t):
        p = crouch(idle(t), b, 1.0)
        p['lean'] += math.sin(t * 2 * math.pi) * 0.3
        return p

    def run_crouch(t):
        p = crouch(idle(0), b, 1.0)
        return walk(p, t, stride=6.0, lift=3.0, bob=0.8, arm_swing=2.5)

    def reload(t):
        p = base_pose(b)
        p['gun'] = 'reload'
        p['rhand'] = (8.0, 2.5, 36)
        # Left hand: to the belt for a fresh magazine, up into the grip, slap, back.
        if t < 0.3:
            p['lhand'] = lerp((7.0, 0.0, 33), (2.0, -6.0, 26), ease(t / 0.3))
        elif t < 0.65:
            p['lhand'] = lerp((2.0, -6.0, 26), (7.5, 1.5, 33.5), ease((t - 0.3) / 0.35))
        elif t < 0.8:
            p['lhand'] = (7.5, 1.5, 34.5)
        else:
            p['lhand'] = lerp((7.5, 1.5, 34.5), (1.0, -9.0, 24), ease((t - 0.8) / 0.2))
        p['lean'] = 1.5
        p['head'] = (0.8, 0.8)
        return p

    def hurt(t):
        p = idle(0)
        k = math.sin(min(1.0, t * 1.25) * math.pi)
        p['fall'] = 0.12 * k
        p['lean'] = -2.0 * k
        p['lhand'] = (-1.0, -10.5, 30 + 5 * k)
        p['rhand'] = (-1.0, 10.5, 30 + 5 * k)
        p['head'] = (-1.0 * k, -0.5 * k)
        return p

    def dying(t):
        p = idle(0)
        p['gun'] = None
        k = ease(min(1.0, t * 1.35))
        p['fall'] = k
        p['fall_dir'] = -1
        p['slide'] = 26 * k
        p['lhand'] = lerp((1.0, -9.0, 24), (-4.0, -13.0, 44), k)
        p['rhand'] = lerp((3.0, 8.5, 24), (-2.0, 14.0, 40), k)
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


def infected_clips():
    b = INFECTED

    def hunch(p, sway=0.0):
        p['lean'] = 5.0 + sway
        p['head'] = (2.0, 2.5)
        p['pelvis'] = (p['pelvis'][0], p['pelvis'][1], b['hip'] - 1.5)
        return p

    def idle(t):
        p = hunch(base_pose(b), math.sin(t * 2 * math.pi) * 0.8)
        s = math.sin(t * 2 * math.pi)
        p['lhand'] = (4.0 + s, -8.0, 20 + s * 0.8)
        p['rhand'] = (3.0 - s, 9.0, 22 - s * 0.8)
        p['twist'] = s * 0.15
        p['lfoot'] = (1.5, -5.0, 0)
        p['rfoot'] = (-2.0, 4.5, 0)
        return p

    def shamble(t):
        p = hunch(base_pose(b), 0.5)
        a = t * 2 * math.pi
        p['lhand'] = (13.0 + math.sin(a) * 1.5, -5.0, 36 + math.cos(a) * 1.0)
        p['rhand'] = (12.0 - math.sin(a) * 1.5, 5.5, 34 - math.cos(a) * 1.0)
        p['twist'] = math.sin(a) * 0.2
        p = walk(p, t, stride=6.0, lift=2.0, bob=1.8, swing_arms=False)
        # The right foot drags.
        rf = p['rfoot']
        p['rfoot'] = (rf[0], rf[1], rf[2] * 0.3)
        return p

    def attack(t):
        p = hunch(base_pose(b))
        if t < 0.4:
            k = ease(t / 0.4)
            p['lhand'] = lerp((6, -8, 30), (2, -10, 50), k)
            p['rhand'] = lerp((6, 8, 30), (2, 10, 50), k)
            p['lean'] = 5 - 4 * k
            p['mouth'] = k
        elif t < 0.65:
            k = ease((t - 0.4) / 0.25)
            p['lhand'] = lerp((2, -10, 50), (17, -3, 28), k)
            p['rhand'] = lerp((2, 10, 50), (17, 3, 28), k)
            p['lean'] = 1 + 8 * k
            p['pelvis'] = (3 * k, 0, b['hip'] - 1.5)
            p['lfoot'] = (6 * k, -5, 0)
            p['mouth'] = 1
        else:
            k = ease((t - 0.65) / 0.35)
            p['lhand'] = lerp((17, -3, 28), (4, -8, 22), k)
            p['rhand'] = lerp((17, 3, 28), (3, 9, 22), k)
            p['lean'] = 9 - 4 * k
            p['pelvis'] = (3 * (1 - k), 0, b['hip'] - 1.5)
            p['lfoot'] = (6 * (1 - k), -5, 0)
            p['mouth'] = 1 - k
        return p

    def taunt(t):
        p = hunch(base_pose(b))
        k = math.sin(t * math.pi)
        p['lean'] = 5 - 6 * k
        p['head'] = (2 - 3 * k, 2.5 - 4 * k)
        p['lhand'] = lerp((4, -8, 22), (3, -13, 48), k)
        p['rhand'] = lerp((3, 9, 22), (3, 13, 48), k)
        p['mouth'] = k
        return p

    def hurt(t):
        p = idle(0)
        k = math.sin(min(1.0, t * 1.25) * math.pi)
        p['fall'] = 0.14 * k
        p['lean'] = 5 - 6 * k
        p['head'] = (2 - 3 * k, 2.5)
        p['mouth'] = k
        return p

    def dying(t):
        p = idle(0)
        k = ease(min(1.0, t * 1.3))
        p['fall'] = k
        p['fall_dir'] = 1
        p['slide'] = -24 * k
        p['lhand'] = lerp((4, -8, 20), (12, -12, 40), k)
        p['rhand'] = lerp((3, 9, 22), (14, 9, 36), k)
        p['blood'] = max(0.0, (t - 0.5) / 0.5) * 1.1
        return p

    def wake_up(t):
        return dying(1.0 - t)

    return [
        ('Idle', 8, [('Idle', 0, 7, 0.18, 1)], [0], idle),
        ('Walk', 12, [('Run', 0, 11, 0.09, 1)], [8, 1], shamble),
        ('Attack', 8, [('Attack_Melee', 0, 7, 0.07, 0)], [3], attack),
        ('Taunt', 10, [('Taunt', 0, 9, 0.1, 0)], [17], taunt),
        ('Hurt', 5, [('Hurt', 0, 4, 0.07, 0)], [5], hurt),
        ('Dying', 12, [('Dying', 0, 11, 0.09, 0)], [6], dying),
        ('WakeUp', 12, [('WakeUp', 0, 11, 0.09, 0)], [19], wake_up),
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
    textures = []
    events = []
    animations = []
    for texture, frames, clip_list, states, pose_for in clips:
        takes_index = pose_for.__code__.co_argcount == 2
        image = render_texture(build, frames, pose_for, takes_index)
        image.save(os.path.join(folder, texture + '.png'), optimize=True)
        texture_name = 'Facility%s%s' % (name, texture)
        textures.append('%s /Assets/Sprites/Facility/%s/%s.png' % (texture_name, name, texture))
        for state in states:
            events.append('0 %d %s' % (state, texture_name))
        for clip, start, end, frame_time, loop in clip_list:
            animations.append('5 %s %d %d %g -1 -1 %d' % (clip, start, end, frame_time, loop))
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


def main():
    entries = write_character(OPERATIVE, operative_clips())
    entries += write_character(INFECTED, infected_clips())
    update_textures_cfg(entries)
    print('wrote %d textures for Operative and Infected' % len(entries))


if __name__ == '__main__':
    main()
