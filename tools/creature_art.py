#!/usr/bin/env python3
"""Makes the sheep, the cocklebur and the spirit wizard, built in code on the stock models' own bones.

    python3 tools/creature_art.py [NAME ...]    # write them
    python3 tools/creature_art.py --check       # the stock bones, hitboxes and motions are all still there

Each is made of sheets of quads in its stock model's rest pose, in GoldSrc units, and each sheet paints its own
part of the picture from where its texels are in space, so that wool and cloth have no seams. A joint that
turns far has bones added part way through its turn, since an .mdl's vertex has one bone. The spirit's hands
are the stock model's.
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
STOCK = "c7358d9e"
PATHS = {"sheep": "models/npc/sheep.mdl", "cocklebur": "models/npc/cocklebur.mdl", "spirit": "models/combo/spiritwiz.mdl"}


def original(name):
    return mdl.Mdl(PATHS[name], subprocess.check_output(["git", "-C", ROOT, "show", "%s:%s" % (STOCK, PATHS[name])]))


def soft(a, lo, hi):
    t = np.clip((a - lo) / (hi - lo), 0, 1)
    return t * t * (3 - 2 * t)


def mix(a, b, t):
    a, b, t = np.asarray(a, float), np.asarray(b, float), np.asarray(t, float)
    return a + (b - a) * (t[..., None] if t.ndim else t)


def bump(p, at, size):
    return np.exp(-(((p - np.array(at)) / np.array(size)) ** 2).sum(-1))


class Rig:
    """The stock model's bones, and those added to them."""

    def __init__(self, name):
        self.stock = original(name)
        self.world = [(np.array(r), np.array(t)) for r, t in self.stock.rest_world()]
        self.index = {b["name"]: b["index"] for b in self.stock.bones}
        self.motions = [self.stock.frames(s) for s in self.stock.sequences()]
        self.added = []

    def frame(self, name):
        i = self.index[name]
        return (i,) + self.world[i]

    def add(self, name, parent, at, turns):
        """A bone at a place in its parent's frame, turned from the parent's own way by turns(sequence, frame)."""
        rot = {None: (0.0, 0.0, 0.0)}
        pos = {None: tuple(at(None, None))}
        for k, (p, _) in enumerate(self.motions):
            rot[k] = [matrix_euler(turns(k, f)) for f in range(len(p))]
            pos[k] = [tuple(at(k, f)) for f in range(len(p))]
        self.added.append((name, parent, pos, rot))
        return self.stock.numbones + len(self.added) - 1

    def ladder(self, child, steps=3):
        """A joint's bones, from its parent's to its own, with steps - 1 between, each turned its share."""
        i = self.index[child]
        b = self.stock.bones[i]
        parent, rest = b["parent"], np.array(b["value"][:3])
        still = euler_matrix(b["value"][3:])
        R, T = self.world[parent]
        out = [(parent, R, T)]
        for n in range(1, steps):
            s = n / steps
            index = self.add("%s %d" % (child[-20:], s * 100), parent,
                             lambda k, f: rest if k is None else rest + (np.array(self.motions[k][0][f][i]) - rest) * s,
                             lambda k, f: turned(euler_matrix(self.motions[k][1][f][i]) @ still.T, s))
            out.append((index, R, self.world[i][1]))
        return out + [(i,) + self.world[i]]


class Skin:
    """A mesh in the making, and its picture."""

    def __init__(self, w, h, ground=(0, 0, 0)):
        self.image = np.tile(np.array(ground, float) / 255.0, (h, w, 1))
        self.verts, self.ride, self.norms, self.tris = [], [], [], []

    def sheet(self, points, where, colour, ride, inside=False, paint=True, flat=False):
        """Rings of points, each closed on itself. where: its part of the picture, x, y, w, h, the rings down it.
        colour(places, normals, along, round) -> 0..255. ride(i, j, place) -> the bone (index, rotation, place)."""
        from scipy.ndimage import map_coordinates
        x, y, w, h = where
        P = np.array(points, float)
        n, m, _ = P.shape
        shape = Shape()
        P, N = shape.grid(P, lambda i, j: (x + 1 + (w - 3) * j / (m - 1), y + 1 + (h - 3) * i / (n - 1)))
        N = N.copy()
        N[:, -1] = N[:, 0]
        turn = -1 if inside else 1
        if paint:
            v, u = np.mgrid[0:h, 0:w]
            v, u = np.clip((v - 1) / (h - 3), 0, 1), np.clip((u - 1) / (w - 3), 0, 1)
            at = [v * (n - 1), u * (m - 1)]
            p, q = (np.stack([map_coordinates(a[..., c], at, order=1) for c in range(3)], -1) for a in (P, N))
            self.image[y:y + h, x:x + w] = np.clip(colour(p, unit(q + 1e-9) * turn, v, u) / 255.0, 0, 1)
        base = len(self.verts)
        for i in range(n):
            for j in range(m):
                bone, R, T = ride(i, j, P[i, j])
                self.verts.append(tuple((P[i, j] - T) @ R))
                self.norms.append(tuple((N[i, j] * turn) @ R))
                self.ride.append(bone)
        for t in shape.tris:
            t = tuple((base + a, base + a, int(round(s)), int(round(r))) for a, s, r in t)
            if len({self.verts[c[0]] for c in t}) == 3:
                self.tris.append(t if inside else t[::-1])

    def mesh(self, skinref):
        return self.verts, self.ride, self.norms, self.ride, skinref, self.tris


def hoops(path, radii, sides, up=(0, 0, 1.0), start=0.0):
    """Rings along a path, square to it. radii: across and upward of each."""
    path = np.array(path, float)
    out = []
    for i, p in enumerate(path):
        way = unit(path[min(i + 1, len(path) - 1)] - path[max(i - 1, 0)])
        u = unit(np.cross(way, up))
        v = np.cross(u, way)
        out.append([p + u * radii[i][0] * math.sin(a) - v * radii[i][1] * math.cos(a)
                    for a in np.linspace(0, 2 * math.pi, sides + 1) + start])
    return out


def smoothed(table, at):
    from scipy.interpolate import PchipInterpolator
    table = np.array(table, float)
    return PchipInterpolator(table[:, 0], table[:, 1:])(at)


# ---- the sheep: y ahead, x to its left ----

MIDDLE = -2.2
#         y     top   under half-width
FLEECE = [(-4.6, 14.0, 9.0, 0.6), (-3.6, 18.6, 3.6, 6.2), (-0.5, 22.0, 0.0, 10.0), (5.0, 24.0, -3.2, 12.0),
          (13.0, 23.4, -2.8, 13.0), (21.0, 23.6, -2.4, 12.4), (27.0, 24.4, -2.6, 11.0), (31.0, 24.6, 1.6, 9.2),
          (34.6, 24.2, 8.0, 7.2), (37.0, 22.4, 10.6, 5.0)]


class Wool:
    """Locks: each a small curl, dark where they part."""

    def __init__(self, size, seed=5):
        from scipy.spatial import cKDTree
        rnd = np.random.default_rng(seed)
        lo, hi = np.array([-20.0, -16, -14]), np.array([16.0, 52, 32])
        self.size = size
        self.at = rnd.uniform(lo, hi, (int(np.prod(hi - lo) / size ** 3 * 1.5), 3))
        self.tone, self.phase = rnd.uniform(-1, 1, len(self.at)), rnd.uniform(0, 6.28, len(self.at))
        self.tree = cKDTree(self.at)
        self.noise = Noise(seed)

    def __call__(self, p, n):
        # Not where the cells are but near it, so that no two locks are alike.
        q = p + 0.55 * self.size * np.stack([self.noise.at(p + k * 9.1, 1.5, 2) for k in range(3)], -1)
        d, i = self.tree.query(q, k=2)
        round_ = np.clip(1 - (d[..., 0] / self.size) ** 2 * 0.9, 0, 1)
        part = soft((d[..., 1] - d[..., 0]) / self.size, 0.0, 0.45)
        way = q - self.at[i[..., 0]]
        side = unit(np.cross(n, (0.3, 0.5, 0.8)) + 1e-9)
        turn = np.arctan2((way * side).sum(-1), (way * np.cross(n, side)).sum(-1))
        curl = np.sin(turn + d[..., 0] / self.size * 9 + self.phase[i[..., 0]])
        fine = self.noise.at(p, 0.42, 2)
        light = 0.42 + 0.26 * round_ + 0.16 * part + 0.13 * curl * round_ + 0.16 * fine + 0.05 * self.tone[i[..., 0]] \
            + 0.16 * self.noise.at(p, 5.0, 2)
        out = mix((150, 134, 112), (250, 245, 232), np.clip(light, 0, 1))
        low = np.clip(soft(p[..., 2], 7, -3) + 0.3 * self.noise.at(p, 4.0, 2) * soft(p[..., 2], 12, 0), 0, 1)
        return out * mix((1, 1, 1), (0.78, 0.69, 0.58), low)


def sheep():
    rig = Rig("sheep")
    skin = Skin(512, 512, (60, 52, 46))
    wool, noise = Wool(1.5), Noise(21)
    head = rig.frame("joint6")
    neck = rig.ladder("joint6", 6)

    ys = np.array([-4.6, -3.6, 0.0, 6.5, 14.0, 21.5, 27.5, 31.5, 34.6, 37.0])
    rings = []
    for y, (top, under, half) in zip(ys, smoothed(FLEECE, ys)):
        ring = []
        for a in np.linspace(0, 2 * math.pi, 13):
            c = math.cos(a)
            p = np.array([MIDDLE + half * math.sin(a), y, (top + under) / 2 - (top - under) / 2 * c])
            lump = 2.0 * noise.at(p[None], 4.2)[0] * min(1.0, half / 6)
            ring.append(p + unit(np.array([math.sin(a), 0, -c])) * lump)
        ring[-1] = ring[0]
        rings.append(ring)
    rings.append([np.array([MIDDLE, 38.0, 17.0])] * 13)  # closed, behind his face
    ys = np.append(ys, 38.0)
    skin.sheet(rings, (0, 0, 512, 300), lambda p, n, t, r: wool(p, n),
               lambda i, j, p: neck[int(round(soft(ys[i], 25.5, 36.0) * (len(neck) - 1)))])

    def hair(p, n, t, r):
        """His face: short and dark, a bare grey nose, a line of a mouth."""
        q = np.abs(p[..., 0] - MIDDLE - 0.4)
        grain = noise.at(p * (1, 0.35, 1), 0.35, 2)
        out = mix((52, 43, 39), (92, 78, 69), 0.45 + 0.35 * grain + 0.3 * soft(n[..., 2], 0.2, 1))
        s = np.stack([q, p[..., 1], p[..., 2]], -1)
        out = mix(out, (128, 108, 98), 0.55 * soft(p[..., 1], 43.6, 46.4))
        out = mix(out, (22, 16, 16), np.clip(1.5 * bump(s, (1.3, 47.3, 9.6), (0.6, 1.0, 0.55)), 0, 1))
        line = np.exp(-((p[..., 2] - (7.0 + 0.18 * (46.5 - p[..., 1]))) / 0.28) ** 2) * soft(p[..., 1], 41.5, 43.5)
        out = mix(out, (24, 17, 17), 0.85 * line)
        out = mix(out, (26, 20, 19), np.clip(1.2 * bump(s, (4.6, 39.4, 16.2), (2.4, 1.9, 1.5)), 0, 0.8))
        return out * mix((1, 1, 1), (0.72, 0.7, 0.7), soft(-n[..., 2], 0.1, 0.9))
    x = MIDDLE + 0.4
    face = [(x, 34.0, 17.4), (x, 37.0, 16.6), (x, 40.0, 14.8), (x, 43.0, 12.2), (x, 45.6, 10.0), (x, 47.3, 8.6), (x, 48.0, 8.1)]
    size = [(4.6, 4.6), (5.2, 5.4), (4.9, 5.0), (3.7, 3.9), (3.2, 3.1), (2.5, 2.2), (0, 0)]
    skin.sheet(hoops(face, size, 8), (0, 302, 256, 208), hair, lambda i, j, p: head)
    # The wool on his crown, down over the forehead.
    skin.sheet(hoops([(x, 33.0, 21.0), (x, 34.0, 21.4), (x, 37.0, 21.4), (x, 39.8, 19.6), (x, 40.6, 18.8)],
                     [(0, 0), (4.4, 2.9), (4.9, 3.3), (3.2, 2.0), (0, 0)], 7),
               (258, 302, 126, 84), lambda p, n, t, r: wool(p, n), lambda i, j, p: head)

    def iris(p, n, t, r):
        c = np.abs(r - 0.5)  # a slot of a pupil, level
        out = mix((150, 106, 44), (84, 54, 22), soft(np.hypot(c / 0.2, (t - 0.55) / 0.35), 0.4, 1.0))
        out = mix(out, (12, 10, 10), np.maximum(soft(np.hypot(c / 0.13, (t - 0.55) / 0.1), 1.15, 0.85),
                                               soft(np.hypot(c / 0.2, (t - 0.55) / 0.36), 0.95, 1.15)))
        return mix(out, (255, 255, 255), soft(np.hypot((r - 0.46) / 0.035, (t - 0.68) / 0.07), 1.2, 0.7))

    def ear(p, n, t, r):
        out = mix((54, 45, 41), (84, 70, 62), 0.5 + 0.5 * noise.at(p, 0.5, 2))
        return mix(out, (158, 116, 106), 0.75 * soft(n[..., 1], 0.15, 0.6) * soft(t, 0.05, 0.25) * soft(t, 1.0, 0.75))

    def leg(p, n, t, r):
        out = mix((50, 42, 38), (88, 75, 66), 0.45 + 0.45 * noise.at(p * (1, 1, 0.4), 0.45, 2))
        cleft = np.exp(-((r - 0.5) / 0.03) ** 2) * (p[..., 2] < -9.5)
        out = mix(out, mix((32, 27, 24), (74, 64, 54), noise.at(p, 0.8, 2) * 0.5 + 0.5), soft(p[..., 2], -9.2, -9.5))
        out = mix(out, (10, 8, 8), cleft)
        return mix(out, wool(p, n), soft(p[..., 2] + 0.9 * noise.at(p, 1.2, 2), -4.4, -3.4))
    for k, side in enumerate((-1, 1)):
        eye = rig.frame("joint8" if side < 0 else "joint9")
        out = unit(np.array([side * 0.86, 0.5, 0.12]))
        at = np.array([x + side * 4.05, 39.7, 16.2])
        ball = hoops([at - (0, 0, 1.35), at - (0, 0, 0.75), at + (0, 0, 0.75), at + (0, 0, 1.35)],
                     [(0, 0), (1.15, 1.15), (1.15, 1.15), (0, 0)], 6, up=out)
        skin.sheet(ball, (386, 302, 62, 62), iris, lambda i, j, p: eye, paint=not k)
        path = [at + (side * 0.2, -3.4, 2.2), at + (side * 3.6, -3.7, 2.2), at + (side * 7.4, -3.4, 0.3), at + (side * 9.6, -3.0, -1.6)]
        skin.sheet(hoops(path, [(0.5, 0.9), (0.6, 2.3), (0.5, 2.0), (0, 0)], 4, start=math.pi / 4), (450, 302, 60, 62), ear,
                   lambda i, j, p: head, paint=not k)

    for n, name in enumerate(("joint2", "joint3", "joint4", "joint5")):
        i = rig.index[name]
        hip = rig.frame(name)
        front = n < 2
        px, py = hip[2][0], hip[2][1]
        px = MIDDLE + (px - MIDDLE) * 0.98
        knee = np.array([px, py + (0.3 if front else -0.7), -5.6])
        # A knee, that folds as the leg comes forward.
        root = rig.world[0][0]
        fold = []
        for p, r in rig.motions:
            ahead = np.array([(root @ euler_matrix(f[i]) @ hip[1].T @ (0, 0, -1.0))[1] for f in r])
            going = np.gradient(np.concatenate([ahead, ahead, ahead]))[len(ahead):2 * len(ahead)] if len(ahead) > 2 else ahead * 0
            fold.append(np.clip(going / max(np.abs(going).max(), 0.02), 0, 1) ** 1.3)
        axis = hip[1].T @ np.array([1.0, 0, 0])
        cross_ = np.array([[0, -axis[2], axis[1]], [axis[2], 0, -axis[0]], [-axis[1], axis[0], 0]])

        def bend(k, f, much):
            a = -math.radians(52) * fold[k][f] * much
            return np.eye(3) + math.sin(a) * cross_ + (1 - math.cos(a)) * cross_ @ cross_
        spot = (knee - hip[2]) @ hip[1]
        shin, half = (rig.add("%s knee %d" % (name, much * 100), i, lambda k, f: spot, lambda k, f, much=much: bend(k, f, much))
                      for much in (1.0, 0.5))
        lower, between = (shin, hip[1], knee), (half, hip[1], knee)
        back = 0.0 if front else -1.5
        path = [(MIDDLE + (px - MIDDLE) * 0.8, py + back * 0.4, 2.0), (px, py + back * 0.6, -2.4), tuple(knee), (px, py - 0.1, -9.3), (px, py + 0.5, -11.2), (px, py + 0.5, -11.21)]
        size = [(0, 0), (2.2, 2.7), (1.45, 1.6), (1.35, 1.45), (1.95, 2.3), (0, 0)]
        skin.sheet(hoops(path, size, 5, up=(0, 1.0, 0)), (258, 388, 126, 122), leg,
                   lambda i, j, p: (hip, hip, between, lower, lower, lower)[i], paint=not n)

    tail = rig.frame("joint7")
    skin.sheet(hoops([(MIDDLE, -2.0, 16.0), (MIDDLE, -4.8, 14.8), (MIDDLE, -6.4, 10.0), (MIDDLE, -6.2, 5.0), (MIDDLE, -5.9, 3.8)],
                     [(1.4, 1.4), (2.0, 1.8), (2.3, 1.8), (1.7, 1.4), (0, 0)], 5, up=(0, 1.0, 0.2)),
               (386, 366, 124, 144), lambda p, n, t, r: wool(p, n), lambda i, j, p: tail)
    return rig.stock.remake(rig.added, {0: indexed(skin.image)}, {0: skin.mesh(0)})


# ---- the cocklebur: a bur as long as x ----

def cocklebur():
    rig = Rig("cocklebur")
    bone = rig.frame("joint1")
    bur, hooks = Skin(256, 128), Skin(64, 64)
    noise = Noise(4)
    middle, size = np.array([0.0, 0.0, 2.35]), np.array([3.35, 2.25, 2.25])

    def husk(p, n, t, r):
        streak = noise.at(np.stack([p[..., 0] * 0.35, np.cos(r * 6.283) * 5, np.sin(r * 6.283) * 5], -1), 0.55, 3)
        spot = noise.at(p, 0.5, 2)
        out = mix((92, 84, 30), (176, 166, 70), np.clip(0.5 + 0.6 * streak + 0.2 * spot, 0, 1))
        out = mix(out, (104, 70, 34), 0.8 * soft(np.abs(p[..., 0]), 2.0, 3.3))
        return mix(out, (60, 46, 20), 0.7 * soft(streak + 0.4 * spot, -0.35, -0.6))
    rings = []
    for t in np.linspace(0, 1, 7):
        x = -math.cos(math.pi * t)
        around = max(math.sin(math.pi * t), 0.0) ** 0.85 if 0 < t < 1 else 0.0
        rings.append([middle + size * (x, around * math.sin(a), -around * math.cos(a)) for a in np.linspace(0, 2 * math.pi, 9)])
    bur.sheet(rings, (0, 0, 256, 128), husk, lambda i, j, p: bone)

    def spine(p, n, t, r):
        return mix(mix((150, 134, 56), (112, 66, 28), soft(t, 0.0, 0.45)), (34, 20, 14), soft(t, 0.45, 0.95)) * (0.85 + 0.3 * np.abs(r - 0.5))[..., None]
    count = 38
    for k in range(count):
        z = 1 - 2 * (k + 0.5) / count
        a = k * 2.39996
        out = np.array([z * 0.93, math.sqrt(1 - z * z) * math.cos(a), math.sqrt(1 - z * z) * math.sin(a)])
        root = middle + size * out * 0.93
        way = unit(out / size)
        long = 2.15 + 0.35 * noise.at(root[None], 1.0)[0]
        curl = unit(np.array([1.0 if z > 0 else -1.0, 0, 0]) - way * way[0] * (1 if z > 0 else -1) + 1e-6)  # each hooks to its end
        path = [root, root + way * long * 0.8, root + way * long + curl * 0.85]
        hooks.sheet(hoops(path, [(0.3, 0.3), (0.15, 0.15), (0, 0)], 3, up=tuple(curl)), (0, 0, 64, 64), spine,
                    lambda i, j, p: bone, paint=not k)
    for side in (-1, 1):  # its two beaks
        root = middle + (3.0, side * 0.5, 0)
        path = [root, root + (1.1, side * 0.45, 0.1), root + (1.9, side * 0.15, 0.25)]
        hooks.sheet(hoops(path, [(0.6, 0.6), (0.34, 0.34), (0, 0)], 4), (0, 0, 64, 64), spine, lambda i, j, p: bone, paint=False)
    return rig.stock.remake([], {0: indexed(bur.image), 1: indexed(hooks.image)}, {0: bur.mesh(0), 1: hooks.mesh(1)})


# ---- the spirit wizard: it looks along -y, its arms out to the sides ----

def spirit():
    rig = Rig("spirit")
    stock = rig.stock
    (sm,) = stock.bodyparts[0]["models"]
    v, vb, n_, nb = stock.verts(sm), stock.vert_bone(sm), stock.norms(sm), stock.norm_bone(sm)
    hand = {b["index"] for b in stock.bones if "Hand" in b["name"] or "Finger" in b["name"]}
    kept = [t for t in stock.tris(stock.meshes(sm)[0]) if any(vb[c[0]] in hand for c in t)]
    vs, ns = sorted({c[0] for t in kept for c in t}), sorted({c[1] for t in kept for c in t})
    va, na = {a: k for k, a in enumerate(vs)}, {a: k for k, a in enumerate(ns)}
    hands = ([v[a] for a in vs], [vb[a] for a in vs], [n_[a] for a in ns], [nb[a] for a in ns], 0,
             [tuple((va[c[0]], na[c[1]], c[2], c[3]) for c in t) for t in kept])

    robe = Skin(512, 512)
    noise = Noise(13)
    bone = lambda name: rig.frame(("Bip01 " if not name.startswith("Bone") else "") + name)

    def cloth(p, fold, worn=0.0):
        """Pale stuff with nothing behind it: fold -1 in a crease .. 1 on its crest."""
        weave = 0.13 * noise.at(p * (1, 1, 0.3), 1.6, 3) + 0.07 * noise.at(p, 0.5, 2) + 0.16 * noise.at(p, 7.0, 2)
        out = mix((66, 80, 108), (232, 240, 247), np.clip(0.56 + 0.36 * fold + weave, 0, 1))
        return mix(out, (72, 90, 122), np.clip(worn, 0, 1))

    def runes(across, up):
        """Letters of nobody's: a stem or two and a stroke or two in each cell. up: -1..1 in the line."""
        cell, u = np.floor(across).astype(int), across % 1
        pick = np.random.default_rng(3).random((64, 6))[cell % 64]
        ink = np.zeros(np.shape(u))
        for k in range(2):
            ink = np.maximum(ink, (np.abs(u - 0.25 - 0.4 * pick[..., k]) < 0.075) * (np.abs(up) < 1))
        ink = np.maximum(ink, np.abs(up - (pick[..., 2] * 1.6 - 0.8) - (pick[..., 3] - 0.5) * 5 * (u - 0.5)) < 0.26)
        return ink * (np.abs(up) < 1) * (np.abs(u - 0.45) < 0.33) * (pick[..., 4] > 0.12)

    #        z     half   y      deep   the bone
    BODY = [(82.6, 6.5, -2.6, 5.0, "Spine3"), (76.5, 13.6, -3.2, 8.2, "Spine3"),
            (70.0, 13.4, -3.4, 8.6, "Spine2"), (62.0, 10.2, -3.3, 7.2, "Spine"), (55.0, 8.4, -3.2, 6.2, "Pelvis"),
            (46.5, 10.4, -2.9, 7.2, "Bone11"), (38.0, 10.6, -2.6, 7.2, "Bone11"), (30.0, 8.4, -1.6, 5.8, "Bone12"),
            (23.0, 5.2, 1.6, 3.8, "Bone13"), (18.0, 2.6, 6.8, 2.2, "Bone14"), (14.5, 0.1, 14.0, 0.1, "Bone14")]
    FOLDS = 6

    def crease(a, z):
        return np.cos(a * FOLDS + 0.7 * np.sin(z * 0.11) + 0.5 * np.sin(a * 2 + z * 0.05))
    rings = []
    for z, half, y, deep, _ in BODY:
        row = []
        for a in np.linspace(0, 2 * math.pi, 12):
            out = 1 + 0.10 * soft(z, 60, 40) * crease(a, z)
            row.append(np.array([half * math.sin(a) * out, y - deep * math.cos(a) * out, z]))
        row[-1] = row[0]
        rings.append(row)

    def gown(p, n, t, r):
        a, z = r * 2 * math.pi, p[..., 2]
        fold = crease(a, z) * (0.35 + 0.65 * soft(z, 66, 40))
        fold = fold - 0.9 * np.exp(-((np.abs(np.sin(a / 2)) * 2 - 0.0) / 0.10) ** 2) * soft(z, 52, 58)  # where its two sides meet
        ragged = soft(z + 5 * noise.at(p, 3.0, 3), 34, 16)
        out = cloth(p, fold, 0.75 * ragged)
        sash = soft(np.abs(z - 56.0 - 0.8 * np.cos(a)), 2.3, 1.9)
        out = mix(out, mix((44, 58, 92), (104, 124, 164), 0.5 + 0.5 * noise.at(p, 0.8, 2)), sash)
        return mix(out, (196, 226, 250), runes(r * 26, (z - 56.0 - 0.8 * np.cos(a)) / 1.35) * 0.9)
    robe.sheet(rings, (0, 0, 256, 510), gown, lambda i, j, p: bone(BODY[i][4]))

    # The hood, its point hanging behind, and the dark in it.
    nod = rig.ladder("Bip01 Head", 2)
    hood = [(9.5, 87.0, 0.2, 0.2), (6.0, 89.6, 2.6, 2.6), (1.5, 88.4, 6.8, 7.2), (-5.0, 88.0, 8.4, 8.6), (-11.8, 87.8, 7.6, 8.6)]

    def brim(a, high):  # it comes to a peak over the brow
        return 1.0 + high * np.clip(-np.cos(a), 0, 1) ** 6
    around = np.linspace(0, 2 * math.pi, 9)
    outer = [[np.array([w * math.sin(a), y + (1.6 * math.cos(a) if k == 4 else 0), z - h * math.cos(a) * brim(a, 0.16 * (k >= 3))]) for a in around]
             for k, (y, z, w, h) in enumerate(hood)]
    robe.sheet(outer, (258, 0, 160, 150),
               lambda p, n, t, r: mix(cloth(p, 0.75 * np.cos(r * 2 * math.pi * 5 + 2.5 * t)), (120, 146, 190), 0.75 * soft(t, 0.93, 0.955)),
               lambda i, j, p: nod[-1 if p[2] > 82.5 else 1])
    inner = [outer[-1], [np.array([5.9 * math.sin(a), -8.6, 87.8 - 6.8 * math.cos(a) * brim(a, 0.1)]) for a in around],
             [np.array([0, -4.6, 87.8])] * len(around)]
    robe.sheet(inner, (420, 0, 90, 90), lambda p, n, t, r: mix((92, 112, 148), (6, 9, 18), soft(t, 0.0, 0.38)), lambda i, j, p: nod[-1], inside=True)
    # A beard is most of what is left of it.
    def beard(p, n, t, r):
        lock = 0.7 * noise.at(p * (1, 1, 0.12), 0.5, 2) * 1.6 + 0.35 * np.sin(r * 2 * math.pi * 5 + 3 * noise.at(p, 4.0))
        return mix(mix((96, 112, 142), (248, 252, 255), np.clip(0.6 + 0.4 * lock, 0, 1)), (24, 32, 50), soft(t, 0.22, 0.0) * 0.9)
    for k, (at, way, long, wide) in enumerate(((0.0, 0.0, 23.0, 3.3), (-2.4, -2.6, 14.0, 2.2), (2.4, 2.4, 15.5, 2.2))):
        path = [(at * 0.7, -8.2, 85.8), (at, -11.6, 83.2), (at + way * 0.45, -13.2 + 0.25 * abs(at), 83.0 - long * 0.42),
                (at + way * 0.55 + 0.5, -13.3 + 0.25 * abs(at), 83.0 - long * 0.75), (at + way - 0.6, -12.4, 83.0 - long)]
        robe.sheet(hoops(path, [(wide * 0.6, 0.6), (wide, 1.3), (wide * 0.95, 1.3), (wide * 0.55, 0.9), (0, 0)], 4, up=(0, 1.0, 0.1)),
                   (420, 92, 90, 118), beard, lambda i, j, p: nod[-1] if i < 3 else nod[1], paint=not k)

    # Sleeves, wide at the hand and lined, with a long rag of each trailing from its hem.
    #         x     top    under  deep
    SLEEVE = [(8.5, 82.6, 69.0, 6.6), (17.0, 84.2, 70.4, 6.4), (24.0, 83.8, 70.8, 6.0), (30.5, 83.6, 68.4, 6.0), (38.5, 84.0, 63.0, 6.2), (47.0, 84.6, 57.0, 6.6)]
    for k, (side, L, first) in enumerate(((1, "L", 1), (-1, "R", 6))):
        flip = np.array([side, 1.0, 1.0])
        shoulder, elbow = rig.ladder("Bip01 %s UpperArm" % L, 4), rig.ladder("Bip01 %s Forearm" % L, 4)
        drape = ["Bone%02d" % (first + j) for j in range(4)]
        hang = rig.ladder(drape[0], 3)
        rag = rig.ladder(drape[1], 3)
        lad = [bone("Spine3"), shoulder[2], shoulder[-1], elbow[2], elbow[-1], elbow[-1]]
        turns = np.linspace(0, 2 * math.pi, 8)

        def hoop(x, top, under, deep, shrink=0.0):
            out = []
            for a in turns:
                low = (1 + math.cos(a)) / 2
                back = 5.0 * low * soft(x, 36, 47)  # the hem runs back under the wrist
                fold = 1 + 0.07 * math.cos(a * 5) * soft(x, 26, 44)
                z = (top + under) / 2 - ((top - under) / 2 - shrink) * math.cos(a) * fold
                out.append(np.array([x - back, -4.2 + (deep - shrink) * math.sin(a) * fold * (1 - 0.35 * low * soft(x, 30, 47)), z]) * flip)
            return out

        def ride(i, j, p, lad=lad, hang=hang):
            low = soft(76.0 - p[2], 0, 11)
            return hang[int(round(low * (len(hang) - 1)))] if i >= 4 and low > 0.1 else lad[i]

        def stuff(p, n, t, r):
            fold = np.cos(r * 2 * math.pi * 5) * (0.3 + 0.7 * soft(t, 0.4, 1)) + 0.35 * np.sin(t * 26 + 3 * noise.at(p, 3.0)) * soft(t, 0.75, 0.3)
            band = soft(np.abs(t - 0.94), 0.045, 0.035)
            out = mix(cloth(p, fold), mix((44, 58, 92), (104, 124, 164), 0.5 + 0.5 * noise.at(p, 0.8, 2)), band)
            return mix(out, (196, 226, 250), runes(r * 22, (t - 0.94) / 0.026) * 0.9)
        rings = [hoop(*s) for s in SLEEVE]
        robe.sheet(rings, (258, 152, 160, 200), stuff, ride, paint=not k)
        lining = [rings[-1], hoop(43.0, 83.4, 61.0, 5.4, 0.4), [np.array([34.0, -4.2, 78.5]) * flip] * len(turns)]
        robe.sheet(lining, (420, 212, 90, 100), lambda p, n, t, r: mix(cloth(p, np.cos(r * 31)) * 0.62, (16, 22, 38), soft(t, 0.05, 0.85)),
                   lambda i, j, p, ride=ride, elbow=elbow: ride(5, j, p) if i < 2 else elbow[-1], inside=True, paint=not k)

        def tatter(p, n, t, r):
            return cloth(p, np.cos(r * 19), 0.8 * soft(t + 0.25 * noise.at(p, 2.0, 2), 0.35, 1.0))
        path = [np.array(q) * flip for q in ((40.0, -4.2, 62.0), (33.0, -4.0, 53.0), (28.0, -3.6, 45.0), (31.0, -3.8, 34.0), (30.2, -4.2, 23.0))]
        frames = [hang[-1], rag[1], rag[-1], bone(drape[2]), bone(drape[3])]
        robe.sheet(hoops(path, [(4.4, 1.2), (3.4, 1.0), (2.5, 0.8), (1.6, 0.6), (0, 0)], 3, up=(0, 1.0, 0)), (258, 354, 120, 156), tatter,
                   lambda i, j, p, frames=frames: frames[i], paint=not k)

    # Rags at the gown's foot.
    for k, (a, long, name) in enumerate(((0.5, 13, "Bone12"), (1.9, 16, "Bone12"), (3.4, 13, "Bone12"), (5.0, 15, "Bone12"))):
        out = np.array([math.sin(a), -math.cos(a), 0])
        top = np.array([0, -2.2, 37.0]) + out * (8.8, 6.0, 0)
        path = [top, top + out * 1.2 + (0, 0.8, -long * 0.55), top + out * 0.4 + (0, 3.2, -long)]
        robe.sheet(hoops(path, [(2.8, 0.5), (1.9, 0.4), (0, 0)], 3, up=tuple(out)), (380, 354, 130, 156), tatter,
                   lambda i, j, p, name=name: bone("Bone11" if i == 0 else name), paint=not k)

    eyes = Skin(16, 16, (214, 244, 255))
    for side in (-1, 1):
        at = np.array([side * 2.5, -8.4, 88.6])
        ring = [at + (side * 1.35 * math.cos(a), -0.25 * side * math.cos(a) * side, 0.62 * math.sin(a) + 0.42 * math.cos(a)) for a in np.linspace(0, 2 * math.pi, 7)]
        eyes.sheet([[at - (0, 0.3, 0)] * 7, ring], (0, 0, 16, 16), None, lambda i, j, p: nod[-1], paint=False)
    glow = eyes.mesh(stock.numtextures + 1)
    glow = glow[:5] + ([t if facing(glow, t, nod[-1]) else t[::-1] for t in glow[5]],)
    return stock.remake(rig.added, {stock.numtextures: indexed(robe.image) + ("robe.bmp",), stock.numtextures + 1: indexed(eyes.image) + ("eyes.bmp",)},
                        {0: hands, 1: robe.mesh(stock.numtextures), 2: glow})


def facing(mesh, tri, frame):
    """If an eye's triangle is wound to be seen from ahead; its normals are set to face there too."""
    verts, _, norms, _, _, _ = mesh
    for c in tri:
        norms[c[1]] = tuple(np.array([0, -1.0, 0]) @ frame[1])
    a, b, c = (np.array(verts[k[0]]) @ frame[1].T for k in tri)
    return np.cross(b - a, c - a)[1] > 0  # GoldSrc winds a face against its normal


MAKERS = {"sheep": sheep, "cocklebur": cocklebur, "spirit": spirit}


def check(name):
    was, now = original(name), mdl.Mdl(os.path.join(ROOT, PATHS[name]))
    same = was.bones == now.bones[:was.numbones] and now.numbones <= 128 and was.hitboxes() == now.hitboxes()
    for a, b in zip(was.sequences(), now.sequences()):
        for x, y in zip(was.frames(a), now.frames(b)):
            same &= all(f == g[:was.numbones] for f, g in zip(x, y))
    return same


def main(argv):
    names = [a for a in argv if not a.startswith("--")] or list(MAKERS)
    if "--check" in argv:
        bad = [n for n in names if not check(n)]
        print("changed: " + ", ".join(bad) if bad else "the bones, hitboxes and motions are the stock models'")
        return 1 if bad else 0
    for name in names:
        data = MAKERS[name]()
        path = os.path.join(ROOT, PATHS[name])
        if "OUT" in os.environ:
            path = os.path.join(os.environ["OUT"], os.path.basename(path))
        with open(path, "wb") as f:
            f.write(data)
        m = mdl.Mdl(path)
        print("%s: %d KB, %d bones, %d triangles" % (name, len(data) // 1024, m.numbones,
                                                     sum(len(m.tris(x)) for x in m.meshes(m.bodyparts[0]["models"][0]))))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
