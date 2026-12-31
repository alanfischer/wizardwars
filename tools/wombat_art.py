#!/usr/bin/env python3
"""Makes Wally: models/combo/wombat.mdl, a furred wombat built in code on the stock model's bones.

    python3 tools/wombat_art.py            # write it
    python3 tools/wombat_art.py --check    # the stock bones, hitboxes and motions are all still there

The shape is made in Wally's own frame: x to a side, s ahead, z up, in GoldSrc units, his feet at z -2.9. His body
and head are one skin, whose rings turn a little at a time from each bone to the next by way of added bones (an
.mdl's vertex has one bone); his legs turn whole, about the middles of his shoulders and haunches.
"""
import math
import os
import subprocess
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mdl
from hand_art import Noise, Shape, euler_matrix, indexed, matrix_euler, turned, unit

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PATH = "models/combo/wombat.mdl"
STOCK = "c7358d9e"
W, H = 1024, 512  # the picture, and what of it is whose
BODY = (760, 400)
LEG = (768, 0, 256, 256)
EAR, NOSE, CLAW, EYE = (768, 264, 128, 120), (904, 264, 112, 80), (904, 352, 48, 96), (960, 352, 56, 56)
MOUTH = (968, 424, 24, 24)

#         s     top   under half-width
RINGS = [(-10.4, 7.6, 6.0, 0.5), (-9.9, 9.6, 4.0, 2.7), (-8.6, 11.3, 2.4, 4.5), (-6.0, 12.7, 1.3, 6.0),
         (-2.5, 13.3, 0.8, 6.6), (2.0, 13.3, 0.5, 6.7), (6.0, 12.8, 0.7, 6.4), (10.0, 12.2, 1.3, 6.0),
         (13.0, 12.1, 2.0, 5.8), (15.5, 12.5, 2.9, 5.8), (17.5, 12.6, 3.3, 5.8), (19.3, 12.1, 3.5, 5.3),
         (20.9, 11.1, 3.7, 4.5), (22.2, 10.1, 3.9, 3.7), (23.3, 9.5, 4.2, 3.2), (24.2, 8.9, 4.7, 2.6), (24.8, 7.7, 5.9, 0.7)]
NOSE_END = RINGS[-1][0]
EYE_AT = np.array([4.0, 20.7, 9.3])


def soft(a, lo, hi):
    t = np.clip((a - lo) / (hi - lo), 0, 1)
    return t * t * (3 - 2 * t)


def body(s, a):
    """The skin at s along him, and a round him: 0 under his belly, pi on his back."""
    from scipy.interpolate import PchipInterpolator
    table = np.array(RINGS)
    top, under, half = (PchipInterpolator(table[:, 0], table[:, k])(s) for k in (1, 2, 3))
    square = np.interp(s, [8, 17, 24], [1.0, 0.86, 0.9])
    x = half * np.sign(np.sin(a)) * np.abs(np.sin(a)) ** square
    z = (top + under) / 2 - (top - under) / 2 * np.sign(np.cos(a)) * np.abs(np.cos(a)) ** square
    side = np.abs(x)

    def bump(s0, z0, ds, dz):
        return np.exp(-((s - s0) / ds) ** 2 - ((z - z0) / dz) ** 2)
    out = 0.7 * bump(11.8, 4.5, 3.0, 3.5) + 0.75 * bump(-4.5, 5.0, 3.8, 4.0) + 0.45 * bump(18.0, 6.8, 1.8, 2.0) \
        + 0.35 * bump(19.8, 10.3, 1.3, 1.0) - 0.45 * bump(EYE_AT[1] + 0.2, EYE_AT[2], 0.9, 0.8) + 0.3 * bump(22.8, 6.0, 1.2, 1.0)
    x = x + np.sign(x) * out * np.clip(side / 2, 0, 1)
    return np.stack([x, np.broadcast_to(s, x.shape), z], -1)


def along(s):
    """The picture's column for s: his face has more of it."""
    return np.interp(s, [-10.4, 14.0, NOSE_END], [0, 420, BODY[0] - 1])


def tone(p):
    """How light his fur is at a place, 0 to 1: dark along the back, light under him and on his cheeks."""
    x, s, z = np.moveaxis(np.asarray(p, float), -1, 0)
    t = 0.8 - 0.55 * soft(z, 2.0, 12.0)
    t = t + 0.3 * np.exp(-((s - 18.6) / 2.0) ** 2 - ((z - 6.4) / 2.0) ** 2)
    t = t - 0.22 * soft(s, 21.4, 23.6) - 0.12 * soft(-s, 5, 10)
    t = t - 0.25 * soft(-z, -0.6, 2.0)
    return np.clip(t, 0, 1)


def colour(t):
    """Fur of that tone."""
    t = np.asarray(t, float)[..., None]
    dark, mid, light = np.array([70, 51, 39]), np.array([126, 95, 71]), np.array([186, 153, 120])
    return np.where(t < 0.5, dark + (mid - dark) * t * 2, mid + (light - mid) * (t * 2 - 1))


def ball(shape, middle, size, texel, rings=8, sides=12, axis=(0, 1, 0)):
    """An ellipsoid with its pole along an axis; size is (across, across, along)."""
    n = unit(np.array(axis, float))
    u = unit(np.cross((0, 0, 1.0) if abs(n[2]) < 0.9 else (1.0, 0, 0), n))
    v = np.cross(n, u)
    points = [[np.array(middle) + u * size[0] * math.sin(a) * math.cos(b) + v * size[1] * math.sin(a) * math.sin(b)
               - n * size[2] * math.cos(a) for b in np.linspace(0, 2 * math.pi, sides + 1)]
              for a in np.linspace(0.02, math.pi - 0.02, rings)]
    return shape.grid(points, lambda i, j: texel(i / (rings - 1), j / sides))


def patch(where, round_=1.0):
    x, y, w, h = where
    return lambda t, r: (x + 1 + (w - 3) * r * round_, y + 1 + (h - 3) * t)


def tube(path, radii, sides=14):
    """Rings along a path, square to it: points for Shape.grid."""
    path = np.array(path, float)
    out = []
    for i, p in enumerate(path):
        way = unit(path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)])
        u = unit(np.cross(way, (0, 1.0, 0.3)))
        v = np.cross(way, u)
        out.append([p + (u * radii[i][0] * math.cos(b) + v * radii[i][1] * math.sin(b))
                    for b in np.linspace(0, 2 * math.pi, sides + 1)])
    return out


SIDES = 12  # round his body: he is as many triangles as the game's other creatures, and his fur is all in the picture


def wombat():
    """[(what it rides on, Shape)]: "body", by how far along him, or a leg's or the tail's bone."""
    rnd = np.random.default_rng(1973)
    noise = Noise(9)
    skin = Shape()
    ss = np.array([-10.4, -10.0, -8.2, -4.0, 2.0, 8.0, 12.5, 15.5, 18.0, 20.2, 21.8, 23.5, 24.5, 24.8])
    angles = np.linspace(0, 2 * math.pi, SIDES + 1)
    P = np.array([body(np.full(len(angles), s), angles) for s in ss])
    P[..., 0] += 0.18 * noise.at(P, 3.0, 2) * np.sign(P[..., 0]) * (np.abs(P[..., 0]) > 0.5)

    P[0], P[-1] = P[0].mean(0), P[-1].mean(0)  # closed at each end

    def texel(i, j):
        half = min(j, SIDES - j)  # a side's picture is the other's too
        return along(ss[i]), 1 + half / (SIDES / 2) * (BODY[1] - 3)
    skin.grid(P, texel)

    # What is on his head: the ears, the eyes, the nose, two good teeth and his whiskers.
    head = Shape()
    ex, ey, ew, eh = EAR
    for side in (-1, 1):
        rings = []
        up = unit(np.array([side * 0.62, -0.1, 1.0]))
        over = unit(np.array([side * 1.0, -0.35, -0.42]))
        over = unit(over - up * (over @ up))
        ahead = np.cross(up, over) * (1 if np.cross(up, over)[1] > 0 else -1)
        for t in (0.0, 0.5, 0.86, 1.0):
            wide = 1.6 * math.sqrt(max(1 - max(t - 0.3, 0) ** 2 / 0.49, 0)) + 0.02
            ring = []
            for b in np.linspace(0, 2 * math.pi, 7):
                c, d = math.cos(b), math.sin(b)
                cup = -0.62 * (1 - c * c) * (1 if d > 0 else 0.55) * min(1, 2.2 * (1 - t) + 0.1)
                ring.append(np.array([side * 3.5, 16.7, 10.9]) + up * 2.95 * t + over * wide * c
                            + ahead * (0.16 * d * wide + cup + 0.55 * c * c))
            rings.append(ring)
        head.grid(rings, lambda i, j: (ex + 1 + (ew - 3) * j / 6, ey + eh - 2 - (eh - 3) * (0, 0.5, 0.86, 1)[i]))
        ball(head, EYE_AT * (side, 1, 1), (0.53, 0.53, 0.46), patch(EYE), 5, 6, (side * 0.86, 0.46, 0.2))
        ball(head, (side * 0.29, 24.42, 5.25), (0.26, 0.13, 0.4), lambda t, r: (CLAW[0] + 24, CLAW[1] + CLAW[3] - 6), 3, 3, (0, 0, 1))
        for k in range(3):
            root = np.array([side * rnd.uniform(2.5, 3.0), rnd.uniform(22.6, 23.7), rnd.uniform(5.7, 7.0)])
            way = np.array([side * 1.0, rnd.uniform(-0.5, 0.35), rnd.uniform(-0.35, 0.3)]) * rnd.uniform(2.0, 3.2)
            base = len(head.verts)
            head.verts += [tuple(p) for p in (root - (0, 0, 0.045), root + (0, 0, 0.045), root + way - (0, 0, 0.25))]
            head.norms += [(0.0, 0.0, 1.0)] * 3
            t = [(base + i, MOUTH[0] + 12, MOUTH[1] + 12) for i in range(3)]
            head.tris += [tuple(t), tuple(t[::-1])]
    ball(head, (0, 24.35, 7.65), (2.0, 1.35, 0.9), patch(NOSE), 5, 8)

    # A leg, by its joints: down from inside him, then the foot, its toes and its claws, digging claws ahead.
    parts = [("body", skin), ("head", head)]
    lx, ly, lw, lh = LEG
    for bone, x, path, radii, foot in (
            ("front", 1, [(3.3, 12.4, 6.2), (3.7, 12.4, 3.5), (4.3, 11.8, 1.2), (4.7, 11.0, -0.7), (4.9, 11.0, -1.9), (4.9, 11.2, -2.5)],
             [(1.6, 1.6), (2.7, 3.0), (2.3, 2.5), (1.85, 1.95), (1.7, 1.75), (1.2, 1.2)], (4.95, 11.9)),
            ("rear", 1, [(2.9, -3.6, 6.6), (3.7, -3.6, 3.9), (4.6, -4.2, 1.4), (5.4, -5.2, -0.8), (5.6, -5.4, -2.0), (5.6, -5.3, -2.5)],
             [(1.8, 1.8), (3.1, 3.9), (2.6, 3.1), (1.9, 2.1), (1.65, 1.8), (1.2, 1.2)], (5.7, -4.4))):
        for side in (-1, 1):
            leg = Shape()
            k = np.array([side, 1, 1])
            t = np.array([0, 1, 2.2, 3.4, 5])
            fine = np.stack([np.interp(t, range(len(path)), np.array(path)[:, i]) for i in range(3)], 1) * k
            thick = np.stack([np.interp(t, range(len(path)), np.array(radii)[:, i]) for i in range(2)], 1)
            leg.grid(tube(fine, thick, 6), lambda i, j: (lx + 1 + (lw - 3) * j / 6, ly + 1 + (lh - 60) * i / 4))
            fx, fs = foot[0] * side, foot[1]
            leather = lambda t, r: (lx + 1 + (lw - 3) * r, ly + lh - 58 + 40 * t)
            ball(leg, (fx, fs - 0.2, -2.05), (1.75, 0.85, 2.2), leather, 5, 6)
            for n, off in enumerate((-1.2, -0.62, 0, 0.62, 1.2)):
                ahead = 1.55 - 0.28 * abs(off)
                root, base = np.array([fx + off * 1.08, fs + ahead, -2.05]), len(leg.verts)
                for b in (90, 210, 330):  # a claw: three sides to a point
                    way = np.array([math.cos(math.radians(b)), 0, math.sin(math.radians(b))])
                    leg.verts.append(tuple(root + way * 0.3))
                    leg.norms.append(tuple(way))
                leg.verts.append(tuple(root + np.array([off * 0.12, 1.95, -0.7])))
                leg.norms.append((0.0, 0.8, 0.6))
                x, y = CLAW[0] + 24, CLAW[1]
                for a, b in ((0, 1), (1, 2), (2, 0)):
                    leg.tris.append(((base + a, x - 10, y + 2), (base + 3, x, y + CLAW[3] - 4), (base + b, x + 10, y + 2)))
            parts.append((("%s%s1" % (bone, "right" if side > 0 else "left")), leg))
    stub = Shape()
    stub.grid(tube([(0, -9.2, 6.9), (0, -10.4, 6.6), (0, -11.2, 6.0), (0, -11.7, 5.3)], [(1.1, 1.1), (1.0, 0.95), (0.7, 0.65), (0.1, 0.1)], 5),
                     lambda i, j: (lx + 1 + (lw - 3) * j / 5, ly + 20 + 40 * i))
    parts.append(("tail", stub))
    return parts


def picture():
    from PIL import Image, ImageDraw
    rnd = np.random.default_rng(5)
    img = Image.new("RGB", (W, H), tuple(colour(0.35).astype(int)))
    d = ImageDraw.Draw(img)
    # His coat: a hair at a time, back along him and down his sides.
    grid_s = np.interp(np.arange(BODY[0]), [0, 420, BODY[0] - 1], [-10.4, 14.0, NOSE_END])
    grid_a = np.linspace(0, math.pi, BODY[1])
    place = body(np.repeat(grid_s[None], BODY[1], 0), np.repeat(grid_a[:, None], BODY[0], 1))
    tones = tone(place)
    img.paste(Image.fromarray((colour(tones) * 0.74).astype(np.uint8)), (0, 0))
    for _ in range(21000):
        x, y = rnd.uniform(0, BODY[0] + 20), rnd.uniform(-4, BODY[1] + 4)
        t = tones[int(np.clip(y, 0, BODY[1] - 1)), int(np.clip(x, 0, BODY[0] - 1))]
        c = colour(np.clip(t + rnd.normal(0, 0.07), 0, 1)) * rnd.uniform(0.76, 1.14)
        long = rnd.uniform(9, 22) * (0.6 if x > 560 else 1)
        d.line([(x, y), (x - long, y - long * rnd.uniform(0.02, 0.42))], fill=tuple(np.clip(c, 0, 255).astype(int)),
               width=int(rnd.integers(1, 4)))
    x0, y0, w, h = LEG
    leg = Image.new("RGB", (w, h), (84, 63, 48))
    ld = ImageDraw.Draw(leg)
    for _ in range(6500):
        x, y = rnd.uniform(0, w), rnd.uniform(-10, h - 60)
        c = colour(np.clip(0.52 - 0.3 * y / h + rnd.normal(0, 0.07), 0, 1)) * rnd.uniform(0.76, 1.12)
        for shift in (-w, 0, w):
            ld.line([(x + shift, y), (x + shift + rnd.normal(0, 3), y + rnd.uniform(8, 20))], fill=tuple(np.clip(c, 0, 255).astype(int)),
                    width=int(rnd.integers(1, 5)))
    ld.rectangle((0, h - 60, w, h), fill=(66, 51, 43))
    for _ in range(1500):
        x, y = rnd.uniform(0, w), rnd.uniform(h - 58, h)
        c = np.array([78, 60, 50]) * rnd.uniform(0.6, 1.25)
        ld.ellipse((x, y, x + 3, y + 2), fill=tuple(c.astype(int)))
    img.paste(leg, (x0, y0))
    out = np.asarray(img, float).copy()

    # On the face: dark round the eye, bare skin at the nose and lips, and the mouth.
    p = place
    eye = np.linalg.norm(p - EYE_AT, axis=-1)
    dark = 0.75 * (1 - soft(eye, 0.55, 1.1)) + 0.35 * np.exp(-((p[..., 1] - 21.7) / 0.9) ** 2 - ((p[..., 2] - 8.1) / 0.5) ** 2)
    pale = np.exp(-((eye - 1.4) / 0.35) ** 2) * (p[..., 2] > 9.2) * 0.3
    bare = soft(p[..., 1], 23.2, 24.2) * soft(p[..., 2], 5.2, 6.4)
    lips = 5.3 + 0.35 * np.exp(-((p[..., 1] - 20.2) / 0.9) ** 2)
    mouth = np.exp(-((p[..., 2] - lips) / 0.13) ** 2) * soft(p[..., 1], 19.6, 20.4)
    under = soft(-p[..., 2], -2.4, 0.2) * 0.25
    face = out[:BODY[1], :BODY[0]]
    face *= (1 + pale)[..., None]
    face += (np.array([52, 40, 37]) - face) * bare[..., None] * 0.85
    face *= (1 - np.clip(dark, 0, 0.85))[..., None] * (1 - 0.8 * mouth)[..., None] * (1 - under)[..., None]

    noise = Noise(3)

    def fill(where, f):
        x, y, w, h = where
        v, u = np.mgrid[0:h, 0:w] / np.array([h, w])[:, None, None]
        out[y:y + h, x:x + w] = f(u, v)

    def grain(u, v, size, seed=0.0):
        return noise.at(np.stack([u * size, v * size, u * 0 + seed], -1), 1.0, 3)[..., None]

    def ear(u, v):  # front, the first half of the way round, is bare within; its rim and its back are furred
        inside = np.clip(np.sin(np.clip(u * 2, 0, 1) * math.pi) * 1.5 - 0.35, 0, 1) * soft(v, 0.1, 0.35)
        fur = colour(np.clip(0.3 + 0.12 * grain(u * 4, v, 9)[..., 0], 0, 1)) * (1 + 0.3 * grain(u * 5, v * 0.6, 14, 4))
        skin_ = np.array([134, 92, 80]) * (1 + 0.12 * grain(u, v, 9, 2)) * (1 - 0.45 * soft(v, 0.5, 1.0))[..., None]
        return fur + (skin_ - fur) * inside[..., None]
    fill(EAR, ear)
    fill(NOSE, lambda u, v: np.array([50, 41, 42]) * (1 + 0.35 * grain(u, v, 26)) + np.array([26, 21, 20]) * soft(np.sin(u * 2 * math.pi), 0.2, 1)[..., None] * soft(v, 0.3, 0.6)[..., None])
    x, y, w, h = NOSE
    v, u = np.mgrid[0:h, 0:w] / np.array([h, w])[:, None, None]
    a = math.pi * (0.02 + 0.96 * v)
    nx, nz = np.sin(a) * np.cos(2 * math.pi * u), np.sin(a) * np.sin(2 * math.pi * u)
    hole = np.exp(-(((np.abs(nx) - 0.46) / 0.17) ** 2 + ((nz + 0.12) / 0.14) ** 2) ** 2) * (v > 0.5)
    out[y:y + h, x:x + w] *= (1 - 0.85 * hole)[..., None]
    fill(CLAW, lambda u, v: (np.array([70, 56, 46]) + (np.array([206, 188, 156]) - np.array([70, 56, 46])) * soft(v, 0.05, 0.7)[..., None])
         * (1 + 0.14 * grain(u * 3, v * 0.3, 8)))

    def eyeball(u, v):  # the pole, v 1, looks out; u goes round it
        c = np.array([30, 19, 13]) + np.array([46, 26, 12]) * np.exp(-((v - 0.72) / 0.09) ** 2)[..., None]
        x_, y_ = (1 - v) * np.cos(u * 2 * math.pi), (1 - v) * np.sin(u * 2 * math.pi)
        shine = np.exp(-(((x_ - 0.02) ** 2 + (y_ - 0.2) ** 2) / 0.007))
        return c + (np.array([250, 248, 240]) - c) * np.clip(shine * 1.4, 0, 1)[..., None]
    fill(EYE, eyeball)
    fill(MOUTH, lambda u, v: np.zeros(u.shape + (3,)) + np.array([20, 14, 14]))
    return np.clip(out, 0, 255) / 255.0


STEPS = np.arange(1, 8) / 8  # how much of a joint's turn each added bone has


def original():
    return mdl.Mdl(PATH, subprocess.check_output(["git", "-C", ROOT, "show", "%s:%s" % (STOCK, PATH)]))


def make():
    rig = original()
    index = {b["name"]: b["index"] for b in rig.bones}
    motions = [rig.frames(s) for s in rig.sequences()]
    # The pose he is built in: standing, as in the stock model's rest, but with his head up and straight.
    turn = {b["name"]: euler_matrix(b["value"][3:]) for b in rig.bones}
    h = index["head"]
    turn["head"] = min((euler_matrix(f[h]) for f in motions[0][1]), key=lambda r: abs(r[0, 2]))
    stand = {}
    for b in rig.bones:
        r, p = turn[b["name"]], np.array(b["value"][:3])
        if b["parent"] >= 0:
            R, T = stand[rig.bones[b["parent"]]["name"]]
            r, p = R @ r, T + R @ p
        stand[b["name"]] = (r, p)

    bones, ladder = [], {}
    for name in ("front", "head", "rear"):
        i = index[name]
        parent = rig.bones[i]["parent"]
        R, T = stand[rig.bones[parent]["name"]]
        ladder[name] = [(parent, R, T)]
        for share in STEPS:
            pos, rot = {None: tuple(rig.bones[i]["value"][:3])}, {None: (0.0, 0.0, 0.0)}
            for k, (p, r) in enumerate(motions):
                pos[k] = [tuple(f[i]) for f in p]
                rot[k] = [matrix_euler(turned(euler_matrix(f[i]) @ turn[name].T, share)) for f in r]
            bones.append(("%s %d" % (name, share * 1000), parent, pos, rot))
            ladder[name].append((rig.numbones + len(bones) - 1, R, stand[name][1]))
        ladder[name].append((i,) + stand[name])

    def rides(what, p):
        if what == "head":
            return ladder["head"][-1]
        if what == "tail":
            return ladder["rear"][-1]
        if what != "body":
            return (index[what],) + stand[what]
        s = p[1]
        for name, lo, hi in (("head", 14.2, 19.0), ("front", 6.5, 13.0), ("rear", 1.5, -7.0)):
            t = (s - lo) / (hi - lo)
            if t > 0:
                t = min(t, 1.0)
                return ladder[name][int(round(t * t * (3 - 2 * t) * (len(ladder[name]) - 1)))]
        return (index["spine"],) + stand["spine"]

    verts, ride, norms, tris = [], [], [], []
    about = np.diag([-1.0, -1.0, 1.0])  # his frame to the model's, which looks along -y
    for what, shape in wombat():
        base = len(verts)
        for v, n in zip(shape.verts, shape.norms):
            v = np.array(v)
            bone, R, T = rides(what, v)
            verts.append(tuple((about @ v - T) @ R))
            norms.append(tuple((about @ np.array(n)) @ R))
            ride.append(bone)
        for t in shape.tris:
            tris.append(tuple((base + i, base + i, int(round(a)), int(round(b))) for i, a, b in t[::-1]))
    return rig.remake(bones, {0: indexed(picture())}, {0: (verts, ride, norms, ride, 0, tris)})


def check():
    was, now = original(), mdl.Mdl(os.path.join(ROOT, PATH))
    same = was.bones == now.bones[:was.numbones] and now.numbones <= 128 and was.hitboxes() == now.hitboxes()
    for a, b in zip(was.sequences(), now.sequences()):
        for x, y in zip(was.frames(a), now.frames(b)):
            same &= all(f == g[:was.numbones] for f, g in zip(x, y))
    return same


def main(argv):
    if "--check" in argv:
        same = check()
        print("his bones, hitboxes and motions are the stock model's" if same else "changed")
        return 0 if same else 1
    data = make()
    path = argv[0] if argv else os.path.join(ROOT, PATH)
    with open(path, "wb") as f:
        f.write(data)
    m = mdl.Mdl(path)
    print("%s: %d KB, %d bones, %d tris" % (path, len(data) // 1024, m.numbones, sum(len(m.tris(x)) for x in m.meshes(m.bodyparts[0]["models"][0]))))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
