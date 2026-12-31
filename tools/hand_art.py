#!/usr/bin/env python3
"""Make the first-person hands (models/hands/*.mdl): realistic hands and sleeves on the game's own rig.

  hand_art.py [NAME ...]        make the named models (all of them when none are given)
  hand_art.py --check           the staves, and every motion, are still the originals' to the bit

The hands are MakeHuman's (CC0: http://www.makehumancommunity.org), its base mesh, rig and photographic
skins, fetched once into build/cc0/makehuman. Each class has its own age, build and complexion, and its
detail (creases, veins, pores, shade) is baked here. The staves, the bones and all of their motion are the
original models', read from git as they stood just before this script first replaced them (STOCK), and
copied as they are.

All of it is made fine and then simplified, over the poses of its own motions, till the whole model is within
BUDGET triangles.

A GoldSrc vertex rides one bone, which tears a hand this fine at its knuckles. So each joint gets a bone
more, between its two and turned half as far, and each forearm two that share out the wrist's twist: their
motion is worked out here from the original's, for every frame. Needs numpy, scipy and Pillow.
"""

import heapq
import io
import json
import math
import os
import subprocess
import sys
import urllib.request
import zipfile

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mdl  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
STOCK = "c7358d9e"
CACHE = os.path.join(ROOT, "build", "cc0", "makehuman")
MH = "https://raw.githubusercontent.com/makehumancommunity/makehuman/master/makehuman/data/"
MH_SKINS = "https://files.makehumancommunity.org/asset_packs/makehuman_system_assets/makehuman_system_assets_cc0.zip"

FINGERS = range(5)
SEGMENTS = ("", "1", "2")
# The biped's bones by the MakeHuman ones whose skin they carry. Its right hand: the left is its mirror image.
CARRIES = {"Hand": ["wrist.R"] + ["metacarpal%d.R" % i for i in range(1, 5)],
           "Arm2": ["lowerarm01.R", "lowerarm02.R"], "Arm1": ["upperarm01.R", "upperarm02.R"]}
for _f in FINGERS:
    for _j, _s in enumerate(SEGMENTS):
        CARRIES["Finger%d%s" % (_f, _s)] = ["finger%d-%d.R" % (_f + 1, _j + 1)]
PARENT = {"Arm1": None, "Arm2": "Arm1", "Hand": "Arm2"}
for _f in FINGERS:
    PARENT["Finger%d" % _f] = "Hand"
    PARENT["Finger%d1" % _f] = "Finger%d" % _f
    PARENT["Finger%d2" % _f] = "Finger%d1" % _f


def original(name):
    data = subprocess.run(["git", "-C", ROOT, "show", "%s:models/hands/%s.mdl" % (STOCK, name)],
                          capture_output=True, check=True).stdout
    return mdl.Mdl(name, data)


# ---- MakeHuman ----

class _Remote(io.RawIOBase):
    """A file on a server, read a range at a time: the skins are a hundredth of their pack."""

    def __init__(self, url):
        ask = urllib.request.Request(url, method="HEAD", headers={"User-Agent": "wizardwars-hand-art"})
        with urllib.request.urlopen(ask) as r:
            self.url, self.size, self.at = r.geturl(), int(r.headers["Content-Length"]), 0

    def seekable(self):
        return True

    def readable(self):
        return True

    def tell(self):
        return self.at

    def seek(self, off, whence=0):
        self.at = off + (0, self.at, self.size)[whence]
        return self.at

    def readinto(self, buf):
        n = min(len(buf), self.size - self.at)
        if n <= 0:
            return 0
        ask = urllib.request.Request(self.url, headers={"User-Agent": "wizardwars-hand-art",
                                                        "Range": "bytes=%d-%d" % (self.at, self.at + n - 1)})
        with urllib.request.urlopen(ask) as r:
            got = r.read()
        buf[:len(got)] = got
        self.at += len(got)
        return len(got)


def fetched(path):
    """A file of MakeHuman's own data, or (a .png) one of its skins."""
    local = os.path.join(CACHE, os.path.basename(path))
    if not os.path.exists(local):
        os.makedirs(CACHE, exist_ok=True)
        if path.endswith(".png"):
            pack = zipfile.ZipFile(io.BufferedReader(_Remote(MH_SKINS), 1 << 20))
            data = pack.read(next(n for n in pack.namelist() if n.endswith("/" + path)))
        else:
            with urllib.request.urlopen(MH + path) as r:
                data = r.read()
        with open(local, "wb") as f:
            f.write(data)
    return local


def unit(v):
    return v / np.linalg.norm(v, axis=-1, keepdims=True)


class Human:
    """MakeHuman's right arm from the middle of the upper arm: verts, quads, UVs, weights by our bones."""

    def __init__(self, shape):
        verts, uvs, faces = [], [], []
        group = ""
        for line in open(fetched("3dobjs/base.obj")):
            t = line.split()
            if not t:
                continue
            if t[0] == "v":
                verts.append([float(c) for c in t[1:4]])
            elif t[0] == "vt":
                uvs.append([float(c) for c in t[1:3]])
            elif t[0] == "g":
                group = t[1]
            elif t[0] == "f" and group == "body":
                faces.append([[int(c) - 1 for c in corner.split("/")[:2]] for corner in t[1:]])
        verts = np.array(verts)
        for target, amount in shape.items():
            for line in open(fetched("targets/" + target + ".target")):
                t = line.split()
                if len(t) == 4 and t[0][0] != "#":
                    verts[int(t[0])] += amount * np.array([float(c) for c in t[1:]])
        skel = json.load(open(fetched("rigs/default.mhskel")))
        self.joint = {k: verts[v].mean(0) for k, v in skel["joints"].items()}
        weights = json.load(open(fetched("rigs/default_weights.mhw")))["weights"]
        names = list(CARRIES)
        w = np.zeros((len(verts), len(names)))
        for i, name in enumerate(names):
            for bone in CARRIES[name]:
                for v, a in weights.get(bone, []):
                    w[v, i] += a
        # From the middle of the upper arm down.
        top, elbow = self.joint["upperarm01.R____head"], self.joint["lowerarm01.R____head"]
        along = (verts - top) @ (elbow - top) / ((elbow - top) @ (elbow - top))
        mine = (w.sum(1) > 0.6) & (along > 0.55)
        faces = [f for f in faces if all(mine[c[0]] for c in f)]
        used = sorted({c[0] for f in faces for c in f})
        at = {v: i for i, v in enumerate(used)}
        self.names = names
        self.verts = verts[used]
        self.faces = np.array([[at[c[0]] for c in f] for f in faces])
        w = w[used] / w[used].sum(1, keepdims=True)
        beside = np.zeros((len(used), len(used)), bool)
        for k in range(4):
            beside[self.faces[:, k], self.faces[:, k - 1]] = beside[self.faces[:, k - 1], self.faces[:, k]] = True
        for _ in range(3):  # its weights change quicker at a joint than one bone a vertex can follow
            w = 0.5 * w + 0.5 * (beside @ w) / beside.sum(1, keepdims=True)
        self.weights = w
        self.corner_uv = np.array([[uvs[c[1]] for c in f] for f in faces])
        self.corner_uvi = np.array([[c[1] for c in f] for f in faces])


# ---- the rig ----

def euler_matrix(e):
    return np.array(mdl._mat_from_euler(*e))


def matrix_euler(m):
    """mdl._mat_from_euler's inverse."""
    y = math.asin(max(-1.0, min(1.0, -m[2, 0])))
    if abs(m[2, 0]) < 0.999999:
        return np.array([math.atan2(m[2, 1], m[2, 2]), y, math.atan2(m[1, 0], m[0, 0])])
    return np.array([math.atan2(-m[1, 2], m[1, 1]), y, 0.0])


def turned(m, share):
    """The rotation m, by a share of its angle."""
    c = max(-1.0, min(1.0, (np.trace(m) - 1) / 2))
    angle = math.acos(c)
    if angle < 1e-7:
        return np.eye(3)
    axis = np.array([m[2, 1] - m[1, 2], m[0, 2] - m[2, 0], m[1, 0] - m[0, 1]])
    if np.linalg.norm(axis) < 1e-6:  # half a turn
        axis = np.linalg.eigh(m)[1][:, -1]
    x, y, z = axis / np.linalg.norm(axis)
    k = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]])
    return np.eye(3) + math.sin(angle * share) * k + (1 - math.cos(angle * share)) * k @ k


def twist(m):
    """How far the rotation m turns about its own x."""
    return 2 * math.atan2(m[2, 1] - m[1, 2], 1 + np.trace(m))


def about_x(a):
    c, s = math.cos(a), math.sin(a)
    return np.array([[1, 0, 0], [0, c, -s], [0, s, c]])


THUMB_ROLL = math.radians(41.7)  # from the plane the thumb's bones lie in to its nail's back
MIRROR = np.diag([1.0, 1.0, -1.0])  # a left bone's frame is the right one's across its own z


class Fit:
    """The human arm in the rig's bones: each vertex by the bone it rides, in that bone's own frame."""

    def __init__(self, human, rig, girth=1.0):
        bones = {b["name"]: b for b in rig.bones}
        self.offset = {n: np.array(bones["Bip01 R " + n]["value"][:3]) for n in CARRIES}
        J = human.joint
        head = {n: J[CARRIES[n][0] + "____head"] for n in CARRIES}
        tip = [J["finger%d-3.R____tail" % (f + 1)] for f in FINGERS]
        knuckles = ["Finger1", "Finger2", "Finger3", "Finger4"]

        # The hand's frame: its wrist and knuckles laid on the rig's, x to the fingers, y out of the palm, z to the thumb.
        a = np.array([head["Hand"]] + [head[k] for k in knuckles])
        b = np.array([np.zeros(3)] + [self.offset[k] for k in knuckles])
        ca, cb = a.mean(0), b.mean(0)
        u, s, vt = np.linalg.svd((a - ca).T @ (b - cb))
        d = np.diag([1, 1, np.sign(np.linalg.det(u @ vt))])
        turn = (u @ d @ vt)  # columns: the hand's axes in MakeHuman's space
        self.scale = np.trace(np.diag(s) @ d) / ((a - ca) ** 2).sum()
        frame = {"Hand": turn}
        across = turn[:, 2]

        def bone_frame(way, hinge):
            x = unit(way)
            z = unit(hinge - x * (hinge @ x))
            return np.stack([x, np.cross(z, x), z], 1)

        for f in FINGERS:
            chain = [head["Finger%d%s" % (f, s)] for s in SEGMENTS] + [tip[f]]
            ways = [chain[i + 1] - chain[i] for i in range(3)]
            hinge = np.cross(ways[0], ways[2]) if f == 0 else across
            if f == 0:  # the thumb bends in its own plane, toward the fingers
                hinge = unit(hinge) if np.cross(unit(hinge), unit(ways[0])) @ unit(head["Finger1"] - chain[0]) > 0 else -unit(hinge)
            for i, s in enumerate(SEGMENTS):
                frame["Finger%d%s" % (f, s)] = bone_frame(ways[i], hinge) @ about_x(THUMB_ROLL if f == 0 else 0)
        elbow = np.cross(head["Hand"] - head["Arm2"], head["Arm2"] - head["Arm1"])  # the biped's bends about -z
        frame["Arm2"] = bone_frame(head["Hand"] - head["Arm2"], elbow)
        frame["Arm1"] = bone_frame(head["Arm2"] - head["Arm1"], elbow)
        self.frame = frame

        # How each bone's skin is stretched along it for its joints to meet the rig's.
        after = {"Arm1": "Arm2", "Arm2": "Hand"}
        for f in FINGERS:
            after["Finger%d" % f], after["Finger%d1" % f] = "Finger%d1" % f, "Finger%d2" % f
        long = {n: np.linalg.norm(self.offset[after[n]]) / np.linalg.norm(head[after[n]] - head[n]) for n in after}
        for f in FINGERS:
            long["Finger%d2" % f] = long["Finger%d1" % f] * 0.5 + self.scale * 0.5
        long["Hand"] = self.scale
        self.long = long

        # The arm at rest: each bone's place with every joint as MakeHuman has it.
        self.rel = {n: (frame[PARENT[n]].T @ frame[n] if PARENT[n] else np.eye(3)) for n in CARRIES}
        self.bind = {}
        for n in CARRIES_IN_ORDER:
            if PARENT[n] is None:
                self.bind[n] = (np.eye(3), np.zeros(3))
            else:
                r, p = self.bind[PARENT[n]]
                self.bind[n] = (r @ self.rel[n], r @ self.offset[n] + p)
        placed = np.zeros_like(human.verts)
        for i, n in enumerate(human.names):
            local = (human.verts - head[n]) @ frame[n] * np.array([long[n], self.scale * girth, self.scale * girth])
            r, p = self.bind[n]
            placed += human.weights[:, i:i + 1] * (local @ r.T + p)
        self.placed = placed
        self.human = human


CARRIES_IN_ORDER = ["Arm1", "Arm2", "Hand"] + ["Finger%d%s" % (f, s) for f in FINGERS for s in SEGMENTS]


# ---- bones between the rig's ----

TWISTS = (1 / 3, 2 / 3, 1.0)  # of the wrist's, along the forearm
FINE = (0.25, 0.5, 0.75)  # of a joint's turn: the wrist's and those the fingers start from
PLAIN = (0.5,)  # and the rest's: a GoldSrc model has no more than 128 bones


def steps_of(n):
    return FINE if n == "Hand" or n[-2] == "r" else PLAIN


ADDED = len(TWISTS) + sum(len(steps_of(n)) for n in CARRIES_IN_ORDER[2:])


class Skin:
    """One hand's skin on its bones: the bones to add (as Mdl.remake takes them), and for each vertex the
    bone it rides and where it and its normal are in that bone's frame.

    Each vertex has a place it should be in every frame, shared smoothly between its bones; it rides the
    one bone, and sits at the one place on it, that keep it nearest to there over all the motions."""

    def __init__(self, rig, fit, side):
        m = MIRROR if side == "L" else np.eye(3)
        self.rig, self.fit, self.side, self.m = rig, fit, side, m
        self.index = {b["name"]: b["index"] for b in rig.bones}
        self.ours = {n: self.index["Bip01 %s %s" % (side, n)] for n in CARRIES}
        self.first = rig.numbones + (0 if side == "R" else ADDED)
        self.motions = [rig.frames(s) for s in rig.sequences()]
        self.poses = [(i, f) for i, (_, r) in enumerate(self.motions) for f in range(0, len(r), 7)]
        self.bones = []
        self.places = {}  # a bone's index: its (rotation, place) from the upper arm, at rest and in each pose
        human = fit.human

        for n in CARRIES_IN_ORDER:
            rest = (m @ fit.bind[n][0] @ m, m @ fit.bind[n][1])
            self.places[self.ours[n]] = [rest] + [self._world(n, *pose) for pose in self.poses]
        joints = {}
        for n in CARRIES_IN_ORDER[2:]:
            rel = m @ fit.rel[n] @ m
            at = tuple(rig.bones[self.ours[n]]["value"][:3])
            joints[n] = [self._add("%s %s %d" % (side, n, share * 100), PARENT[n], n, at,
                                   lambda c, share=share, rel=rel, n=n: self._between(c, rel, share, n == "Hand"))
                         for share in steps_of(n)]
        rel = m @ fit.rel["Hand"] @ m
        twists = [self._add("%s Arm2 twist%d" % (side, share * 100), "Arm2", "Hand", (0.0, 0.0, 0.0),
                            lambda c, share=share: about_x(twist(c @ rel.T) * share)) for share in TWISTS]

        # How much of each vertex goes with each bone, those between included.
        col = {n: human.weights[:, i] for i, n in enumerate(human.names)}
        share = {b: np.zeros(len(human.verts)) for b in self.places}
        r2, p2 = fit.bind["Arm2"]
        along = ((fit.placed - p2) @ r2)[:, 0] / np.linalg.norm(fit.offset["Hand"])
        turning = np.clip((along - 0.1) / 0.85, 0, 1)
        turning = turning * turning * (3 - 2 * turning)

        def spread(ladder, at, much):
            """much, at a place 0..1 between the first and the last of a joint's bones."""
            x = np.clip(at, 0, 1) * (len(ladder) - 1)
            for i, b in enumerate(ladder):
                share[b] += much * np.clip(1 - np.abs(x - i), 0, 1)

        # A bone's share of a vertex goes to the joints it has with the vertex's other bones.
        pairs = [(PARENT[n], n) for n in CARRIES if PARENT[n]]
        beside = {n: sum(col[b if a == n else a] for a, b in pairs if n in (a, b)) for n in CARRIES}
        for a, b in pairs:
            of_a = col[a] * col[b] / np.maximum(beside[a], 1e-9)
            of_b = col[b] * col[a] / np.maximum(beside[b], 1e-9)
            ends = [twists[-1] if a == "Arm2" else self.ours[a], self.ours[b]]
            spread(ends[:1] + joints.get(b, []) + ends[1:], of_b / np.maximum(of_a + of_b, 1e-9), of_a + of_b)
        for n in CARRIES:
            alone = col[n] * (beside[n] <= 1e-9)
            if n == "Arm2":
                spread([self.ours[n]] + twists, turning, alone)
            else:
                share[self.ours[n]] += alone
        self._settle(share)

    def _world(self, n, seq, frame):
        """Bone n's place from the upper arm in a frame of a motion."""
        r, p = np.eye(3), np.zeros(3)
        chain = []
        while n != "Arm1":
            chain.append(self.ours[n])
            n = PARENT[n]
        pos, rot = self.motions[seq]
        for b in reversed(chain):
            p = r @ np.array(pos[frame][b]) + p
            r = r @ euler_matrix(rot[frame][b])
        return r, p

    @staticmethod
    def _between(c, rel, share, wrist):
        if not wrist:
            return rel @ turned(rel.T @ c, share)
        d = c @ rel.T  # a wrist's bend is shared out here, and its twist is all the forearm's
        t = about_x(twist(d))
        return turned(d @ t.T, share) @ t @ rel

    def _add(self, name, parent, child, at, local):
        child, up = self.ours[child], self.ours[parent]
        at = np.array(at)
        rest = local(self.m @ self.fit.rel[self._named(child)] @ self.m)
        pos, rot = {None: tuple(at)}, {None: matrix_euler(rest)}
        turns = {}
        for i, (_, r) in enumerate(self.motions):
            pos[i] = [tuple(at)] * len(r)
            rot[i] = []
            for f, frame in enumerate(r):
                turns[i, f] = local(euler_matrix(frame[child]))
                e = matrix_euler(turns[i, f])
                # The short way from rest: a step across the half turn would spin it round.
                rot[i].append([a - 2 * math.pi * round((a - b) / (2 * math.pi)) for a, b in zip(e, rot[None])])
        self.bones.append((name, up, pos, rot))
        index = self.first + len(self.bones) - 1
        self.places[index] = [(r @ t, r @ at + p) for (r, p), t in
                              zip(self.places[up], [rest] + [turns[pose] for pose in self.poses])]
        return index

    def _named(self, index):
        return next(n for n, i in self.ours.items() if i == index)

    def _settle(self, share):
        m, faces = self.m, self.fit.human.faces
        index = sorted(self.places)
        rest = self.fit.placed @ m
        R = np.array([[r for r, _ in self.places[b]] for b in index])  # bones x poses x 3 x 3
        P = np.array([[p for _, p in self.places[b]] for b in index])
        w = np.stack([share[b] for b in index], 1)
        w /= w.sum(1, keepdims=True)
        local = np.einsum("bji,bvj->bvi", R[:, 0], rest[None] - P[:, None, 0])
        spot = np.einsum("vb,btij,bvj->tvi", w, R, local) + np.einsum("vb,btj->tvj", w, P)
        normal = np.array([smooth_normals(s, faces) for s in spot]) * (-1 if self.side == "L" else 1)
        best = np.full(len(rest), np.inf)
        self.bone = np.zeros(len(rest), int)
        self.verts = np.zeros_like(rest)
        self.norms = np.zeros_like(rest)
        for k, b in enumerate(index):
            near = w[:, k] > 0.02
            mine = np.einsum("tji,tvj->tvi", R[k], spot - P[k][:, None])
            mid = mine.mean(0)
            off = ((mine - mid) ** 2).sum(2).mean(0)
            off[~near] += 1e6
            better = off < best
            best[better] = off[better]
            self.bone[better] = b
            self.verts[better] = mid[better]
            self.norms[better] = unit(np.einsum("tji,tvj->vi", R[k], normal))[better]
        self.error = np.sqrt(best)


def smooth_normals(verts, quads):
    q = verts[quads]
    flat = np.cross(q[:, 2] - q[:, 0], q[:, 3] - q[:, 1])
    out = np.zeros_like(verts)
    for k in range(4):
        np.add.at(out, quads[:, k], flat)
    return unit(out)


# ---- fewer triangles ----

HIDDEN = 0.6  # of a sleeved forearm, from its elbow: left out
BUDGET = 1490  # a model's triangles, its staff's among them
TIPS = ["%d2" % f for f in FINGERS]
POSES = 8  # of all the motions', the most unlike each other: what is simplified is to look right in each


def halves(quads, uvs):
    """Quads as triangles: (vertices, uvs, which quad's)."""
    return [(tuple(int(q[k]) for k in t), tuple(int(c[k]) for k in t), i)
            for i, (q, c) in enumerate(zip(quads, uvs)) for t in ((0, 1, 2), (0, 2, 3))]


def cross(a, b):
    return np.stack([a[..., 1] * b[..., 2] - a[..., 2] * b[..., 1], a[..., 2] * b[..., 0] - a[..., 0] * b[..., 2],
                     a[..., 0] * b[..., 1] - a[..., 1] * b[..., 0]], -1)


def turn(a, b, c):
    return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])


def simplify(verts, faces, uv, budget, weigh=None):
    """Triangles collapsed, each time one vertex onto a neighbour, till budget are left. verts: each pose's.
    faces: (vertices, uvs, anything). A picture's seams go only along themselves. weigh: how much each face's
    shape matters in each pose."""
    tris = {i: f for i, f in enumerate(faces)}
    around = {}
    for i, (t, _, _) in tris.items():
        for v in t:
            around.setdefault(v, set()).add(i)
    poses = len(verts)
    ends = np.concatenate([verts, np.ones(verts.shape[:2] + (1,))], 2)
    Q = np.zeros((verts.shape[1], poses, 4, 4))

    def plane(n, p, w):
        q = np.concatenate([n, -(n * p).sum(-1, keepdims=True)], -1)
        return q[..., None] * q[..., None, :] * w[..., None, None]
    edges = {}
    for i, (t, _, _) in tris.items():
        a, b, c = (verts[:, v] for v in t)
        n = cross(b - a, c - a)
        size = np.sqrt((n * n).sum(-1)) + 1e-12
        n = n / size[:, None]
        much = size if weigh is None else size * weigh[:, i]
        q = plane(n, a, much)
        for v in t:
            Q[v] += q
        for k in range(3):
            edges.setdefault(tuple(sorted((t[k], t[(k + 1) % 3]))), []).append((n, much / size))
    for (a, b), sides in edges.items():
        if len(sides) == 1:  # a cut end keeps its outline
            n, w = sides[0]
            d = verts[:, b] - verts[:, a]
            q = plane(unit(cross(d, n)), verts[:, a], 3 * w * (d * d).sum(-1))
            Q[a] += q
            Q[b] += q

    def cost(u, v):
        p = ends[:, v]
        d = verts[0, u] - verts[0, v]
        return float(np.einsum("ki,kij,kj->", p, Q[u] + Q[v], p)) / poses + 1e-5 * float(d @ d)

    def allowed(u, v):
        shared = [i for i in around[u] if v in tris[i][0]]
        to = {}
        for i in shared:
            t, c, _ = tris[i]
            a, b = c[t.index(u)], c[t.index(v)]
            if to.setdefault(a, b) != b:
                return None
        by_u, by_v = ({x for i in around[w] for x in tris[i][0]} - {u, v} for w in (u, v))
        if len(by_u & by_v) != len(shared):
            return None
        if len(shared) == 2 and any(sum(x in tris[i][0] for i in around[u]) == 1 for x in by_u):
            return None  # an edge's vertex goes only along the edge
        rest = [i for i in around[u] if i not in shared]
        for i in rest:
            t, c, _ = tris[i]
            if c[t.index(u)] not in to:
                return None
            a, b = uv[list(c)], uv[[to[x] if t[k] == u else x for k, x in enumerate(c)]]
            if turn(*a) * turn(*b) <= 0:
                return None
        if rest:
            old = np.array([tris[i][0] for i in rest])
            p, q = verts[:, old], verts[:, np.where(old == u, v, old)]
            n, m = (cross(x[:, :, 1] - x[:, :, 0], x[:, :, 2] - x[:, :, 0]) for x in (p, q))
            n2, m2 = (n * n).sum(-1), (m * m).sum(-1)
            if m2.min() < 1e-12 or ((n * m).sum(-1) < 0.35 * np.sqrt(n2 * m2)).any():
                return None
        return to
    heap = [(cost(u, v), u, v, 0) for a, b in edges for u, v in ((a, b), (b, a))]
    heapq.heapify(heap)
    age = {v: 0 for v in around}
    while len(tris) > budget and heap:
        _, u, v, made = heapq.heappop(heap)
        if u not in around or v not in around or made != age[u] + age[v] or not any(v in tris[i][0] for i in around[u]):
            continue
        to = allowed(u, v)
        if to is None:
            continue
        for i in list(around[u]):
            t, c, tag = tris[i]
            if v in t:
                for x in t:
                    around[x].discard(i)
                del tris[i]
            else:
                tris[i] = (tuple(v if x == u else x for x in t), tuple(to[y] if x == u else y for x, y in zip(t, c)), tag)
                around[v].add(i)
        del around[u]
        Q[v] += Q[u]
        near = {x for i in around[v] for x in tris[i][0]}
        for x in near:
            age[x] += 1
        done = set()
        for x in near:
            for y in {y for i in around[x] for y in tris[i][0]} - {x}:
                for a, b in ((x, y), (y, x)):
                    if (a, b) not in done:
                        done.add((a, b))
                        heapq.heappush(heap, (cost(a, b), a, b, age[a] + age[b]))
    return list(tris.values())


def lighter(rig, bones, textures, meshes, loose=()):
    """What Mdl.remake takes, with meshes simplified all together, so that the whole model is within BUDGET. loose: the
    meshes that may be coarser. What the player sees most of, over the motions, keeps the most."""
    full = mdl.Mdl("", rig.remake(bones, textures, meshes))
    (sm,) = rig.bodyparts[0]["models"]
    staff = sum(len(rig.tris(m)) for i, m in enumerate(rig.meshes(sm)) if i not in meshes)
    lists, at, faces, uvs, ids = {}, 0, [], [], {}
    for i, (v, _, _, _, _, tris) in meshes.items():
        if id(v) not in lists:
            lists[id(v)] = (at, i)
            at += len(v)
        base = lists[id(v)][0]
        for t in tris:
            c = []
            for k in t:
                key = (i, k[2], k[3])
                if key not in ids:
                    ids[key] = len(uvs)
                    uvs.append(k[2:])
                c.append(ids[key])
            faces.append((tuple(base + k[0] for k in t), tuple(c), i))
    spots = np.concatenate([np.array(meshes[i][0], float) for _, i in lists.values()])
    ride = np.concatenate([np.array(meshes[i][1]) for _, i in lists.values()])
    used = np.unique([f[0] for f in faces])
    every = []
    for s in full.sequences():
        pos, rot = full.frames(s)
        for f in range(0, len(pos), 7):
            world = full.bone_world(pos[f], rot[f])
            r, p = np.array([w[0] for w in world]), np.array([w[1] for w in world])
            every.append(np.einsum("vij,vj->vi", r[ride], spots) + p[ride])
    every = np.array(every)
    some = every[:, used[::23]]
    chosen = [0]
    far = np.full(len(every), np.inf)
    while len(chosen) < min(POSES, len(every)):
        far = np.minimum(far, ((some - some[chosen[-1]]) ** 2).sum((1, 2)))
        chosen.append(int(far.argmax()))
    poses = every[chosen]
    # The player's eye is at the model's origin, looking along x.
    corners = poses[:, np.array([f[0] for f in faces])]
    middle = corners.mean(2)
    away = np.linalg.norm(middle, axis=2)
    face = unit(cross(corners[:, :, 2] - corners[:, :, 0], corners[:, :, 1] - corners[:, :, 0]))
    seen = (face * middle).sum(2) / away < 0.25
    ahead = middle[..., 0] / away > 0.6
    weigh = (10 / np.maximum(away, 4)) ** 2 * np.where(seen, 1, 0.3) * np.where(ahead, 1, 0.12)
    weigh *= np.array([0.6 if f[2] in loose else 1.0 for f in faces])
    tips = np.array([b["name"][-2:] in TIPS and "Finger" in b["name"] for b in full.bones])[ride]
    weigh *= np.array([12.0 if tips[list(f[0])].all() else 1.0 for f in faces])  # small, and all in how round they are
    left = simplify(poses, faces, np.array(uvs, float), BUDGET - staff, weigh)
    out = {}
    for i, (v, b, n, nb, ref, _) in meshes.items():
        base = lists[id(v)][0]
        mine = [([k - base for k in t], c) for t, c, tag in left if tag == i]
        keep = sorted({k for t, _ in mine for k in t})
        to = {k: j for j, k in enumerate(keep)}
        out[i] = ([v[k] for k in keep], [b[k] for k in keep], [n[k] for k in keep], [nb[k] for k in keep], ref,
                  [tuple((to[k], to[k]) + tuple(uvs[c]) for k, c in zip(t, cs)) for t, cs in mine])
    return bones, textures, out


# ---- the skin's picture ----

ATLAS = (768, 1024)
HAND_AT = (8, 8, 752, 724)  # x, y, width, height of the hand's part, then of the arm's
ARM_AT = (8, 742, 752, 274)


class Canvas:
    """Where every texel of the hand's picture is on the hand: its place and facing in the hand's own
    frame, how far along the forearm it is, and whose finger's."""

    def __init__(self, fit):
        human = fit.human
        uv = human.corner_uv * (2048, -2048) + (0, 2048)  # in the photograph's pixels
        arm = self.arm = uv[:, :, 0].max(1) < 0.2 * 2048
        self.uv = np.zeros_like(uv)
        self.boxes = []
        for part, (x, y, w, h) in ((~arm, HAND_AT), (arm, ARM_AT)):
            lo, hi = uv[part].reshape(-1, 2).min(0), uv[part].reshape(-1, 2).max(0)
            scale = np.array([w, h]) / (hi - lo)
            self.uv[part] = (uv[part] - lo) * scale + (x, y)
            self.boxes.append((x, y, w, h, lo, scale))
        r, p = fit.bind["Hand"]
        place = (fit.placed - p) @ r
        face = smooth_normals(fit.placed, human.faces) @ r
        r2, p2 = fit.bind["Arm2"]
        along = ((fit.placed - p2) @ r2)[:, 0]
        fingers = np.stack([sum(human.weights[:, i] for i, n in enumerate(human.names)
                                if n.startswith("Finger%d" % f)) for f in FINGERS], 1)
        # Along each finger, from its knuckle: 1 at its first joint, 2 at its second, 3 at its tip.
        reach = np.zeros((len(place), 5))
        for f in FINGERS:
            marks = [fit.bind["Finger%d%s" % (f, s)] for s in SEGMENTS]
            tip = marks[2][1] + marks[2][0][:, 0] * np.linalg.norm(fit.offset["Finger%d1" % f]) * 1.05
            points = [mark[1] for mark in marks] + [tip]
            best = np.full(len(place), np.inf)
            for i in range(3):
                d = points[i + 1] - points[i]
                t = (fit.placed - points[i]) @ d / (d @ d)
                off = np.linalg.norm(fit.placed - points[i] - np.clip(t, 0, 1)[:, None] * d, axis=1)
                t = np.clip(t, 0 if i else -9, 1.3 if i == 2 else 1)
                reach[off < best, f] = (i + t)[off < best]
                best = np.minimum(best, off)
        shade = self.shade(fit.placed, human.faces)
        values = np.concatenate([place, face, along[:, None], fingers, reach, shade[:, None]], 1)
        w, h = ATLAS
        out = np.zeros((h, w, values.shape[1]))
        self.inside = np.zeros((h, w), bool)
        for quad, corners in zip(human.faces, self.uv):
            for tri in ((0, 1, 2), (0, 2, 3)):
                a, b, c = corners[list(tri)]
                lo = np.maximum(np.floor(np.minimum(np.minimum(a, b), c)).astype(int) - 1, 0)
                hi = np.minimum(np.ceil(np.maximum(np.maximum(a, b), c)).astype(int) + 2, (w, h))
                X, Y = np.meshgrid(np.arange(lo[0], hi[0]) + 0.5, np.arange(lo[1], hi[1]) + 0.5)
                area = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1])
                if abs(area) < 1e-9:
                    continue
                v = ((X - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (Y - a[1])) / area
                u = ((b[0] - a[0]) * (Y - a[1]) - (X - a[0]) * (b[1] - a[1])) / area
                hit = (v >= -0.02) & (u >= -0.02) & (u + v <= 1.02)
                q = values[quad[list(tri)]]
                rows, cols = np.nonzero(hit)
                vv, uu = v[hit][:, None], u[hit][:, None]
                out[rows + lo[1], cols + lo[0]] = q[0] * (1 - vv - uu) + q[1] * vv + q[2] * uu
                self.inside[rows + lo[1], cols + lo[0]] = True
        self.place, self.face, self.along = out[..., :3], out[..., 3:6], out[..., 6]
        self.finger, self.reach, self.dim = out[..., 7:12], out[..., 12:17], out[..., 17]
        self.back = np.clip(-self.face[..., 1] * 1.6 + 0.1, 0, 1)
        self.seams = self._seams(human)

    @staticmethod
    def shade(verts, quads):
        """How much of the light round about reaches each vertex past the rest of the hand."""
        q = verts[quads]
        mid = q.mean(1)
        flat = np.cross(q[:, 2] - q[:, 0], q[:, 3] - q[:, 1]) / 2
        area = np.linalg.norm(flat, axis=1)
        flat = flat / np.maximum(area, 1e-9)[:, None]
        face = smooth_normals(verts, quads)
        way = mid[None] - verts[:, None]
        far2 = (way ** 2).sum(2) + 1e-6
        way /= np.sqrt(far2)[..., None]
        over = np.clip(np.einsum("vfi,vi->vf", way, face), 0, 1) * np.clip(-np.einsum("vfi,fi->vf", way, flat), 0, 1)
        return np.clip(1 - (over * area / (math.pi * far2 + area)).sum(1) * 1.1, 0.25, 1)

    def _seams(self, human):
        """Texels either side of each seam: (copies' x, y, which point of the seam)."""
        sides = {}
        for quad, corners, ids in zip(human.faces, self.uv, human.corner_uvi):
            for k in range(4):
                a, b = int(quad[k]), int(quad[(k + 1) % 4])
                key = (min(a, b), max(a, b))
                ends = (corners[k], corners[(k + 1) % 4])
                ids2 = (ids[k], ids[(k + 1) % 4])
                sides.setdefault(key, []).append((ends, ids2) if a < b else (ends[::-1], ids2[::-1]))
        out, point = [], 0
        for pair in sides.values():
            if len(pair) == 2 and pair[0][1] != pair[1][1]:
                for t in np.linspace(0, 1, 6)[:-1]:
                    for ends, _ in pair:
                        x, y = ends[0] * (1 - t) + ends[1] * t
                        out.append((x, y, point))
                    point += 1
        return np.array(out)

    def spread(self, image, how=6):
        """The picture blurred without the outside of the hand running in."""
        from scipy.ndimage import gaussian_filter
        inside = self.inside.astype(float)
        under = gaussian_filter(inside, how)
        return np.stack([gaussian_filter(image[..., c] * inside, how) for c in range(image.shape[-1])], -1) \
            / np.maximum(under, 1e-6)[..., None]

    def photograph(self, name):
        from PIL import Image
        photo = Image.open(fetched(name)).convert("RGB")
        photo = photo.resize((2048, 2048), Image.LANCZOS) if photo.size != (2048, 2048) else photo
        out = np.zeros((ATLAS[1], ATLAS[0], 3))
        for x, y, w, h, lo, scale in self.boxes:
            x0, y0 = max(x - 6, 0), max(y - 6, 0)
            x1, y1 = min(x + w + 6, ATLAS[0]), min(y + h + 6, ATLAS[1])
            box = [(x0 - x) / scale[0] + lo[0], (y0 - y) / scale[1] + lo[1],
                   (x1 - x) / scale[0] + lo[0], (y1 - y) / scale[1] + lo[1]]
            part = photo.transform((x1 - x0, y1 - y0), Image.EXTENT, box, Image.BICUBIC)
            keep = self.inside[y0:y1, x0:x1]
            out[y0:y1, x0:x1][keep] = np.asarray(part, float)[keep]
        return self.joined(out / 255.0)

    def joined(self, image, how=26):
        """The two sides of each seam brought to one colour, fading into each."""
        from scipy.ndimage import gaussian_filter
        soft = self.spread(image, 5)
        xi = np.clip(self.seams[:, 0].astype(int), 0, ATLAS[0] - 1)
        yi = np.clip(self.seams[:, 1].astype(int), 0, ATLAS[1] - 1)
        point = self.seams[:, 2].astype(int)
        colour = soft[yi, xi]
        good = colour.sum(1) > 0
        mean = np.zeros((point.max() + 1, 3))
        count = np.zeros(point.max() + 1)
        np.add.at(mean, point[good], colour[good])
        np.add.at(count, point[good], 1)
        off = mean[point] / np.maximum(count[point], 1)[:, None] - colour
        off[~good | (count[point] < 2)] = 0
        push, weight = np.zeros(image.shape), np.zeros(image.shape[:2])
        np.add.at(push, (yi, xi), off)
        np.add.at(weight, (yi, xi), 1.0)
        near = np.zeros(image.shape)
        total = np.zeros(image.shape[:2])
        for size, gain in ((3, 1.0), (how, 0.25)):
            total += gain * gaussian_filter(weight, size) * size
            for c in range(3):
                near[..., c] += gain * gaussian_filter(push[..., c], size) * size
        return image + near / np.maximum(total, 1e-6)[..., None] * np.clip(total / 0.12, 0, 1)[..., None]


class Noise:
    """Smooth noise through space, so that it has no seams where the picture does."""

    def __init__(self, seed):
        self.grid = np.random.default_rng(seed).random((32, 32, 32))

    def at(self, place, size, octaves=1):
        from scipy.ndimage import map_coordinates
        out, total = 0.0, 0.0
        for o in range(octaves):
            p = np.moveaxis(place, -1, 0) / size * 2 ** o + 7.3 * o + 16
            out = out + map_coordinates(self.grid, p, order=1, mode="grid-wrap") / 2 ** o
            total += 1 / 2 ** o
        return out / total * 2 - 1


def ridge(across, width):
    """The light and dark of something round under the skin, by how far from its middle."""
    a = across / width
    return np.exp(-a * a) - 0.75 * np.exp(-(a / 2.2) ** 2)


def to_line(x, z, points):
    """How far each (x, z) is from a line through the points."""
    best = np.full(x.shape, 9e9)
    for (ax, az), (bx, bz) in zip(points, points[1:]):
        dx, dz = bx - ax, bz - az
        t = np.clip(((x - ax) * dx + (z - az) * dz) / (dx * dx + dz * dz), 0, 1)
        best = np.minimum(best, np.hypot(x - ax - t * dx, z - az - t * dz))
    return best


# On the hand's back, from the wrist (0, 0) to the fingers (+x) and to the thumb (+z).
VEINS = [[(-9, -.9), (-5, -.5), (-2, -.9), (0, -.7), (1.2, -.75), (2.2, -.1), (3.3, .05)],
         [(1.2, -.75), (2.3, -.85), (3.4, -.75)], [(-6, .7), (-2.5, .45), (-.5, .9), (.8, .95), (1.9, .55), (3.2, .85)],
         [(1.9, .55), (2.2, -.1)], [(-5, -.5), (-3.4, .1), (-2.5, .45)], [(-9, .9), (-6, .7)]]
SCAR = [[(.7, .9), (3.1, -.9)], [(.9, -.8), (2.9, .7)], [(1.3, .1), (1.9, .75)], [(2.4, .2), (2.7, -.5)]]


def lightning_scar(rnd):
    """A Lichtenberg figure: what a strike leaves, branching up the hand from the wrist."""
    lines = []

    def grow(x, z, way, left, width):
        points = [(x, z)]
        while left > 0:
            step = rnd.uniform(0.12, 0.3)
            way = way * 0.94 + rnd.normal(0, 0.26)
            x, z = x + step * math.cos(way), z + step * math.sin(way)
            points.append((x, z))
            left -= step
            if rnd.random() < 0.42 and width > 0.012:
                grow(x, z, way + rnd.choice([-1, 1]) * rnd.uniform(0.4, 1.0), left * rnd.uniform(0.35, 0.7), width * 0.62)
        lines.append((points, width))
    grow(-4.5, -0.4, 0.05, 9.0, 0.045)
    grow(-0.8, 0.1, 0.25, 4.6, 0.04)
    grow(0.2, -0.2, -0.25, 3.6, 0.035)
    return lines


def picture(canvas, look):
    """A hand's skin: the photograph, its colour, and what is drawn on it. See LOOKS."""
    from scipy.ndimage import gaussian_filter
    from scipy.spatial import cKDTree
    photo = canvas.photograph(look["photo"])
    inside = canvas.inside
    x, y, z = np.moveaxis(canvas.place, -1, 0)
    back = canvas.back
    noise = Noise(look.get("seed", 1))
    rnd = np.random.default_rng(look.get("seed", 1))

    # The photograph's own detail, over the complexion asked for.
    mean = photo[inside].mean(0)
    smooth = np.where(inside[..., None], canvas.spread(photo, 14), 1)
    detail = np.where(inside[..., None], photo, 1) / smooth
    broad = smooth / mean
    tone = np.array(look["tone"]) / 255.0
    skin = tone * broad ** 0.9 * detail ** look.get("detail", 1.7)

    # Warm where the blood is: finger ends, knuckles, the palm's heel.
    joints = np.zeros(x.shape)
    ends = np.zeros(x.shape)
    creases = np.zeros(x.shape)
    warp = noise.at(canvas.place, 0.35, 2) + 0.7 * noise.at(canvas.place, 0.12)
    broken = np.clip(0.55 + 0.9 * noise.at(canvas.place + 5, 0.22, 2), 0, 1)
    for f in FINGERS:
        on, r = canvas.finger[..., f], canvas.reach[..., f]
        for j, size in ((0, 0.34), (1, 0.24), (2, 0.18)):
            joints += on * np.exp(-((r - j) / size) ** 2) * (0.6 if j == 0 else 1)
            if j:
                for c, much in ((-0.16, .5), (-0.07, 1), (0.02, .9), (0.1, .7), (0.19, .4)):
                    line = np.exp(-((r - j - c - 0.06 * warp) / 0.02) ** 2)
                    creases += on * back * line * much * (0.75 if j == 2 else 1) * broken
        ends += on * np.clip((r - 2.25) / 0.6, 0, 1)
    flush = np.clip(0.45 * joints * back + 0.6 * ends + 0.25 * (1 - back), 0, 1)[..., None]
    skin *= 1 + flush * (np.array(look.get("flush", (1.03, 0.9, 0.89))) - 1)
    skin *= 1 + 0.05 * noise.at(canvas.place, 0.9, 3)[..., None] * np.array([0.6, 1.0, 1.1])

    # Sinews from the wrist to the knuckles, and veins across them.
    sinew = np.zeros(x.shape)
    for kx, kz in ((3.6, 1.15), (3.8, .48), (3.7, -.36), (3.6, -1.1)):
        d = to_line(x, z, [(0.4, kz * 0.28), (kx, kz)])
        sinew += ridge(d, 0.13) * np.clip((x - 0.7) / 1.2, 0, 1) * np.clip((4.1 - x) / 0.5, 0, 1)
    skin *= 1 + (look.get("sinews", 0.2) * sinew * back)[..., None]
    wx, wz = x + 0.12 * noise.at(canvas.place, 0.8, 2), z + 0.12 * noise.at(canvas.place + 9, 0.8, 2)
    vein = np.zeros(x.shape)
    for line in VEINS:
        vein = np.maximum(vein, np.exp(-(to_line(wx, wz, line) / 0.1) ** 2))
    # They sink and come up again, and are deeper in the arm.
    vein *= np.clip(0.65 + 0.7 * noise.at(canvas.place + 11, 1.3, 2), 0.1, 1) * np.where(x < 0, 0.55, 1)
    side = gaussian_filter(vein, 2.0)
    lit = np.roll(side, -2, 0) - np.roll(side, 2, 0)
    vein *= back
    much = look.get("veins", 0.4)
    skin *= 1 + much * (0.42 * lit * back)[..., None]
    skin *= 1 - much * vein[..., None] * (1 - np.array(look.get("vein", (0.80, 0.93, 1.0))))

    # Creases at the joints, then the fine net that all skin is covered in.
    skin *= 1 - np.clip(look.get("creases", 0.3) * creases, 0, 0.6)[..., None] * np.array([0.9, 1.0, 1.0])
    points = canvas.place[inside][rnd.choice(inside.sum(), 34000, replace=False)]
    near = cKDTree(points).query(canvas.place[inside], k=2, workers=-1)[0]
    net = np.zeros(x.shape)
    net[inside] = np.clip(1 - (near[:, 1] - near[:, 0]) / 0.022, 0, 1)
    net = (net - net[inside].mean()) * np.clip(1 + x / 1.5, 0, 1)  # the arm's texels are too long for it
    skin *= 1 - look.get("net", 0.07) * (net * (0.45 + 0.55 * back))[..., None]

    # Age: spots. Work: dirt in what is creased, and under the nails. Fire: soot at the finger ends.
    if "spots" in look:
        at = canvas.place[inside][rnd.choice(inside.sum(), look["spots"], replace=False)]
        d, which = cKDTree(at).query(canvas.place + 0.03 * noise.at(canvas.place, 0.1)[..., None], workers=-1)
        size = rnd.uniform(0.03, 0.12, len(at))[which]
        spot = np.clip((size - d) / 0.05, 0, 1) * back * rnd.uniform(0.3, 1.0, len(at))[which]
        skin *= 1 - spot[..., None] * np.array([0.22, 0.34, 0.42])
    if "dirt" in look:
        grime = np.clip(0.5 * noise.at(canvas.place + 3, 0.7, 4) + 0.35 * (1 - canvas.dim) * 3 + 0.5 * creases
                        + 0.2 * np.clip(net, 0, 1) + 0.6 * ends * (0.5 + 0.5 * noise.at(canvas.place, 0.3, 2)), 0, 1)
        dirt = np.array(look["dirt"][1]) / 255.0
        a = (grime * look["dirt"][0])[..., None]
        skin = skin * (1 - a) + dirt * skin.mean(-1, keepdims=True) * 1.6 * a
    if "scar" in look:
        kind, much, colour = look["scar"]
        lines = [(p, 0.035) for p in SCAR] if kind == "cross" else lightning_scar(rnd)
        mark = np.zeros(x.shape)
        j = 0.05 * noise.at(canvas.place, 0.15, 2)
        for line, width in lines:
            mark = np.maximum(mark, np.exp(-(to_line(x + j, z + j, line) / width) ** 2))
        if kind == "cross":  # and what sewed it up
            for (ax, az), (bx, bz) in (p for p in SCAR[:2]):
                n = int(math.hypot(bx - ax, bz - az) / 0.3)
                for i in range(1, n):
                    cx, cz = ax + (bx - ax) * i / n, az + (bz - az) * i / n
                    ux, uz = -(bz - az), bx - ax
                    s = 0.17 / math.hypot(ux, uz)
                    mark = np.maximum(mark, 0.9 * np.exp(-(to_line(
                        x + j, z + j, [(cx - ux * s, cz - uz * s), (cx + ux * s, cz + uz * s)]) / 0.02) ** 2))
        mark = (mark * back * much)[..., None]
        skin *= 1 - mark * (1 - np.array(colour))

    # The nails: what of the photograph is pale there, by the class's own colour.
    nail = np.zeros(x.shape)
    for f in FINGERS:
        nail += canvas.finger[..., f] * np.clip((canvas.reach[..., f] - 2.35) / 0.1, 0, 1)
    nail *= np.clip((back - 0.55) / 0.25, 0, 1)
    pale = np.minimum(skin, tone * np.array([1.22, 1.24, 1.26]))  # the photograph's are lit too brightly
    skin += (pale - skin) * np.clip(ends * 1.5, 0, 1)[..., None]
    if "nails" in look:
        skin = skin * (1 - 0.75 * nail[..., None]) + np.array(look["nails"]) / 255.0 * 0.75 * nail[..., None]
    skin *= (0.42 + 0.58 * canvas.dim)[..., None] ** np.array([0.8, 1.05, 1.1])
    return np.clip(skin, 0, 1)


def indexed(image, inside=None):
    """A picture as 8-bit texels and their palette, its colours run out past its edges for the mipmaps."""
    from PIL import Image
    from scipy.ndimage import distance_transform_edt
    if inside is not None:
        near = distance_transform_edt(~inside, return_distances=False, return_indices=True)
        image = image[near[0], near[1]]
    whole = Image.fromarray((np.clip(image, 0, 1) * 255 + 0.5).astype(np.uint8))
    q = whole.quantize(256, method=Image.Quantize.MEDIANCUT, kmeans=2, dither=Image.Dither.NONE)
    q = whole.quantize(palette=q, dither=Image.Dither.FLOYDSTEINBERG)
    return whole.width, whole.height, q.tobytes(), bytes(q.getpalette())[:768].ljust(768, b"\0")


# ---- sleeves ----

SLEEVE = (256, 512)  # round it, and from the elbow to the hem: closer together there, where it is seen
CLOSER = 2.0
ROUND, DOWN = 48, 20


def width(look):
    return SLEEVE[0] * (2 if look.get("leaves") else 1)


def sleeve(fit, look):
    """A wizard's hanging sleeve about the right forearm, in its bone's frame: verts, normals, and tris
    of (vertex, s, t). It hangs to +y as the old ones did, open wide at the wrist, and is lined."""
    noise = Noise(77)
    length = fit.offset["Hand"][0]
    rows = []
    hem = look.get("hem", 0.0)
    for j in range(DOWN + 7):
        inner = j > DOWN  # past the hem: back up the inside
        t = 1.0 if j == DOWN else j / DOWN if not inner else 1 - (j - DOWN) * 0.035
        ring = []
        for i in range(ROUND + 1):
            a = 2 * math.pi * (i % ROUND) / ROUND
            low = (1 - math.cos(a)) / 2  # 0 over the wrist, 1 where it hangs
            top = np.interp(t, [0, 0.45, 1], [1.75, 2.35, 1.95])
            hang = np.interp(t, [0, 0.4, 0.75, 1], [2.2, 3.0, 3.9, 5.1])
            half = np.interp(t, [0, 0.45, 1], [1.7, 1.95, 2.0])
            y = -top + (top + hang) * low
            z = half * math.sin(a) * (1 - 0.25 * low * t)
            x = 0.4 + t * (length - 0.35 - 1.75 * low ** 1.5)
            x += t ** 6 * hem * abs(math.sin(a * 5.5))
            # Folds: long ones that open toward the hem, and cloth bunched toward the elbow.
            p = np.array([math.cos(a), math.sin(a), 0.0])
            fold = 0.24 * t * (0.35 + 0.65 * low) * math.sin(a * 7 + 2.2 * noise.at(p[None], 0.9)[0]) \
                + 0.12 * (1 - 0.6 * t) * math.sin(t * 30 + 2.5 * noise.at(p[None] + t, 0.8)[0])
            out = unit(np.array([0, -math.cos(a) * half, math.sin(a) * (top + hang) / 2]))
            depth = 0.0 if not inner else -0.11 - 0.02 * (j - DOWN)
            ring.append(np.array([x, y, z]) + out * (fold + depth))
        rows.append(ring)
    P = np.array(rows)
    n = len(rows)
    tris = []
    quads = []
    ids = np.arange(n * (ROUND + 1)).reshape(n, ROUND + 1)
    weld = ids.copy()
    weld[:, ROUND] = weld[:, 0]
    for j in range(n - 1):
        for i in range(ROUND):
            corners = [(j, i), (j, i + 1), (j + 1, i + 1), (j + 1, i)]
            quads.append([weld[c] for c in corners])
            def st(c):
                v = c[0] / DOWN if c[0] <= DOWN else 1 - (c[0] - DOWN) * 0.02
                v *= 0.82 + 0.09 * (1 - math.cos(2 * math.pi * c[1] / ROUND))  # the hem's band is narrower on top
                return (int(weld[c]), int(round(c[1] / ROUND * width(look))), int(round(v ** CLOSER * (SLEEVE[1] - 2))))
            a, b, c, d = map(st, corners)
            tris += [(a, b, c), (a, c, d)]
    verts = P.reshape(-1, 3)
    quads = np.array(quads)
    norms = smooth_normals(verts, quads)
    if (norms[weld[5, 0]] @ np.array([0, -1, 0])) < 0:
        norms = -norms
        tris = [t[::-1] for t in tris]
    return verts, norms, tris


def cloth(old, look):
    """A sleeve's picture: the old one's colours, down its length, as woven cloth with folds."""
    from PIL import Image, ImageDraw
    import texture_kit as kit
    from scipy.ndimage import gaussian_filter
    w, h = width(look), SLEEVE[1]
    name, _, ow, oh, rgb = old
    was = np.frombuffer(rgb, np.uint8).reshape(oh, ow, 3) / 255.0
    if look.get("pattern"):  # its embroidery, sharp again, twice round
        big = Image.fromarray((was * 255).astype(np.uint8)).resize((w // 2, h), Image.BICUBIC)
        base = np.tile(np.asarray(big, float) / 255.0, (1, 2, 1))
        base = np.clip((base - 0.16) * 1.35 + 0.1, 0.03, 1) * np.array([1.0, 0.93, 0.8])
    elif look.get("leaves"):
        base = np.ones((h, w, 3)) * np.array(look["leaves"]) / 255.0
    else:
        rows = np.median(was, 1)
        down = (np.arange(h) / h) ** (1 / CLOSER)
        base = np.repeat(rows[np.minimum((down * oh).astype(int), oh - 1)][:, None], w, 1)
        base = gaussian_filter(base, (1.6, 0, 0))
        grey = base.mean(-1, keepdims=True)
        base = grey + (base - grey) * look.get("colour", 0.85)
    weave = np.asarray(kit.cc0("Fabric061", "Color").convert("L").resize((w, w), Image.LANCZOS), float)
    relief = np.asarray(kit.cc0("Fabric061", "NormalGL").convert("RGB").resize((w, w), Image.LANCZOS), float) / 127.5 - 1
    weave = weave / weave.mean() * (1 + 0.55 * relief[..., 0] - 0.55 * relief[..., 1])
    weave = np.tile(weave / weave.mean(), (max(h // w, 1), 1))
    around, along = np.meshgrid(np.arange(w) / w * 2 * math.pi, (np.arange(h) / h) ** (1 / CLOSER))
    ring = np.stack([np.cos(around), np.sin(around), along * 2.5], -1)
    noise = Noise(5)
    folds = np.sin(around * 7 + 2.2 * noise.at(ring * (1, 1, 0), 0.9) + 1.2 * noise.at(ring, 0.8, 2)) * along \
        + 0.8 * np.sin(along * 42 + 5 * noise.at(ring + 4, 0.7, 2)) * (1 - along) ** 0.7
    shade = 1 + 0.17 * folds + 0.13 * noise.at(ring + 8, 0.35, 3)
    out = base * weave[..., None] ** 0.35 * shade[..., None]
    if look.get("leaves"):
        rnd = np.random.default_rng(3)
        img = Image.fromarray((np.clip(out, 0, 1) * 255).astype(np.uint8))
        for k in range(170):
            low = k / 170
            cy = h * (0.45 + 0.56 * low) + rnd.normal(0, 9)
            cx, size, lean = rnd.uniform(0, w), rnd.uniform(34, 56), rnd.normal(0, 0.45)
            green = np.array([58, 88, 34]) * rnd.uniform(0.6, 1.35) + np.array([rnd.uniform(0, 34), 0, 0])
            for shift in (-w, 0, w):
                d = ImageDraw.Draw(img)
                at = lambda u, v: (cx + shift + size * (v * math.cos(lean) + u * math.sin(lean)) * 0.6,
                                   cy + size * (u * math.cos(lean) - v * math.sin(lean) * 0.42))
                edge = [at(u, s * math.sin(math.pi * min(1, (u + 1) / 2) ** 0.8) * 0.95)
                        for s, us in ((1, np.linspace(-1, 1, 12)), (-1, np.linspace(1, -1, 12))) for u in us]
                d.polygon([(px + 1.5, py + 2.5) for px, py in edge], fill=tuple((green * 0.32).astype(int)))
                d.polygon(edge, fill=tuple(np.clip(green, 0, 255).astype(int)))
                d.polygon(edge[:12], fill=tuple(np.clip(green * 1.18, 0, 255).astype(int)))
                d.line([at(-1, 0), at(0.9, 0)], fill=tuple((green * 0.62).astype(int)), width=1)
        out = np.asarray(img, float) / 255.0 * np.clip(shade, 0.8, 1.2)[..., None]
    return np.clip(out, 0, 1)


# ---- the models ----

YOUNG, MIDDLE, OLD = ("%s_lightskinned_male_diffuse.png" % a for a in ("young", "middleage", "old"))
STRONG = {"macrodetails/caucasian-male-young": 1.0, "macrodetails/universal-male-young-maxmuscle-averageweight": 0.7}
LEAN = {"macrodetails/caucasian-male-young": 1.0, "macrodetails/universal-male-young-averagemuscle-minweight": 0.3}
AGED = {"macrodetails/caucasian-male-old": 1.0, "macrodetails/universal-male-old-averagemuscle-minweight": 0.6}
GAUNT = {"macrodetails/caucasian-male-old": 1.0, "macrodetails/universal-male-old-minmuscle-minweight": 1.0}

# Each class's: which of its meshes are skin, the first of them all of it now, and which its sleeve.
LOOKS = {
    "fire": {"skin": [2], "shape": STRONG, "girth": 1.1, "photo": YOUNG, "seed": 1, "tone": (190, 118, 84), "veins": .55,
             "sinews": .28, "flush": (1.04, .86, .83), "dirt": (.5, (52, 40, 34))},
    "ice": {"skin": [1], "shape": LEAN, "girth": 1.04, "photo": YOUNG, "seed": 2, "tone": (172, 158, 186), "veins": .85,
            "vein": (.7, .8, 1.0), "sinews": .24, "flush": (.9, .78, 1.0), "nails": (120, 122, 168)},
    "life": {"skin": [0], "shape": LEAN, "girth": 1.05, "photo": YOUNG, "seed": 3, "tone": (214, 158, 130), "veins": .3,
             "sinews": .16, "creases": .24},
    "lightning": {"skin": [0], "shape": STRONG, "girth": 1.08, "photo": YOUNG, "seed": 4, "tone": (196, 140, 108),
                  "veins": .4, "sinews": .24, "scar": ("bolt", .75, (.9, .5, .5))},
    "wind": {"skin": [0], "shape": LEAN, "girth": 1.05, "photo": MIDDLE, "seed": 5, "tone": (208, 148, 128), "veins": .45,
             "sinews": .22, "flush": (1.05, .83, .84), "creases": .36},
    "archmage": {"skin": [0, 1], "sleeve": 2, "shape": AGED, "girth": 1.05, "photo": OLD, "seed": 6, "tone": (194, 144, 112),
                 "veins": 1.0, "sinews": .42, "creases": .5, "net": .11, "spots": 60, "cloth": {}},
    "earth": {"skin": [0, 1], "sleeve": 2, "shape": STRONG, "girth": 1.13, "photo": MIDDLE, "seed": 7, "tone": (176, 120, 86),
              "veins": .6, "sinews": .3, "creases": .5, "net": .1, "dirt": (.6, (70, 50, 34)), "cloth": {}},
    "nature": {"skin": [0, 1], "sleeve": 2, "shape": STRONG, "girth": 1.06, "photo": MIDDLE, "seed": 8, "tone": (186, 134, 98),
               "veins": .5, "sinews": .26, "creases": .42, "net": .09, "dirt": (.35, (58, 56, 30)),
               "cloth": {"leaves": (44, 62, 30), "hem": 0.4}},
    "death": {"skin": [0, 1], "sleeve": 2, "shape": GAUNT, "girth": .98, "photo": OLD, "seed": 9, "tone": (136, 140, 120),
              "veins": 1.1, "vein": (.55, .6, .72), "sinews": .5, "creases": .5, "net": .12, "flush": (.86, .8, .9),
              "nails": (50, 46, 42), "scar": ("cross", .85, (.2, .13, .13)), "cloth": {"pattern": True}},
}


def make(name):
    if name == "bear":
        return make_bear()
    look = LOOKS[name]
    rig = original(name)
    (sm,) = rig.bodyparts[0]["models"]
    skins = rig.textures()
    refs = [mesh["skinref"] for mesh in rig.meshes(sm)]
    human = Human(look["shape"])
    fit = Fit(human, rig, look["girth"])
    canvas = Canvas(fit)
    bones, meshes, textures = [], {}, {}
    first = look["skin"][0]
    verts, ride, norms, tris = [], [], [], []
    arms = []
    cuffs = ([], [], [], [])
    r2, p2 = fit.bind["Arm2"]
    inward = ((fit.placed - p2) @ r2)[:, 0] / np.linalg.norm(fit.offset["Hand"])
    for side in "RL":
        skin = Skin(rig, fit, side)
        bones += skin.bones
        base = len(verts)
        verts += [tuple(v) for v in skin.verts]
        ride += [int(b) for b in skin.bone]
        norms += [tuple(n) for n in skin.norms]
        for quad, corners, arm in zip(human.faces, canvas.uv, canvas.arm):
            if "sleeve" in look and inward[quad].max() < HIDDEN:
                continue  # nobody sees up his sleeve
            c = [(base + int(v), base + int(v), int(round(s)), int(round(t))) for v, (s, t) in zip(quad, corners)]
            for t in ((0, 1, 2), (0, 2, 3)):  # GoldSrc winds a face against its normal
                a, b, d = (c[k] for k in (t if side == "L" else t[::-1]))
                (arms if arm else tris).append((a, b, d))
        if "sleeve" in look:
            v, n, t = sleeve(fit, look["cloth"])
            base = len(cuffs[0])
            cuffs[0].extend(tuple(p) for p in v @ skin.m)
            cuffs[1].extend([skin.ours["Arm2"]] * len(v))
            cuffs[2].extend(tuple(p) for p in n @ skin.m)
            for tri in t:
                tri = tri if side == "L" else tri[::-1]
                cuffs[3].append(tuple((base + i, base + i, s, r) for i, s, r in tri))
    textures[refs[first]] = indexed(picture(canvas, look), canvas.inside)
    if len(look["skin"]) > 1:
        # The arm has a mesh of its own, as it had: the game knows a staff's meshes by their numbers, and an
        # empty one would have none. It's in the hand's picture now, and the one it had is next to nothing.
        meshes[look["skin"][1]] = (verts, ride, norms, ride, refs[first], arms)
        textures[refs[look["skin"][1]]] = (8, 8, bytes(64), bytes(int(c) for c in look["tone"]) * 256)
    else:
        tris += arms
    meshes[first] = (verts, ride, norms, ride, refs[first], tris)
    if "sleeve" in look:
        meshes[look["sleeve"]] = (cuffs[0], cuffs[1], cuffs[2], cuffs[1], refs[look["sleeve"]], cuffs[3])
        for i, old in enumerate(skins):
            if "sleeve" in old[0].lower():
                textures[i] = indexed(cloth(old, look["cloth"]))
    return rig.remake(*lighter(rig, bones, textures, meshes, [look.get("sleeve")]))


# ---- the bear's paws ----
# In its right hand's frame: z to the claws, the palm on +x, y across.

FUR, HORN = (256, 512), (128, 128)
TOES = [(-2.35, 4.3, 0.92), (-1.4, 4.95, 1.0), (-0.4, 5.15, 1.05), (0.6, 4.95, 1.0), (1.5, 4.25, 0.92)]  # y, z, size


class Shape:
    def __init__(self):
        self.verts, self.norms, self.tris = [], [], []

    def grid(self, points, texel, normals=None):
        """A sheet of quads closed round its second way, facing out; texel(i, j) -> (s, t)."""
        P = np.array(points)
        n, m, _ = P.shape
        base = len(self.verts)
        index = np.arange(n * m).reshape(n, m)
        weld = index.copy()
        weld[:, -1] = weld[:, 0]
        quads = np.array([[weld[i, j], weld[i, j + 1], weld[i + 1, j + 1], weld[i + 1, j]]
                          for i in range(n - 1) for j in range(m - 1)])
        flat = P.reshape(-1, 3)
        N = np.nan_to_num(smooth_normals(flat, quads))
        middle = P[:, :-1].mean(1, keepdims=True).repeat(m, 1).reshape(-1, 3)
        flip = ((flat - middle) * N).sum() < 0
        N = -N if flip else N
        self.verts += [tuple(p) for p in flat]
        self.norms += [tuple(p) for p in N]
        for i in range(n - 1):
            for j in range(m - 1):
                a, b, c, d = ((base + int(weld[u]),) + tuple(int(round(k)) for k in texel(*u))
                              for u in ((i, j), (i, j + 1), (i + 1, j + 1), (i + 1, j)))
                for t in ((a, b, c), (a, c, d)):
                    self.tris.append(t[::-1] if flip else t)
        return flat.reshape(n, m, 3), N.reshape(n, m, 3)


def lump(middle, size, rings=9, sides=14, bend=None):
    """An ellipsoid's points, its poles along z."""
    out = []
    for i in range(rings):
        a = math.pi * (0.02 + 0.96 * i / (rings - 1))
        out.append([np.array([middle[0] + size[0] * math.sin(a) * math.cos(b), middle[1] + size[1] * math.sin(a) * math.sin(b),
                              middle[2] - size[2] * math.cos(a)]) for b in np.linspace(0, 2 * math.pi, sides + 1)])
    return out


def paw():
    """The right one, with its arm: (furred shape, horn and leather shape)."""
    noise = Noise(31)
    fur, horn = Shape(), Shape()
    zs = np.concatenate([np.linspace(-14.2, -1, 22), np.linspace(-0.4, 5.2, 14)])
    body = []
    for z in zs:
        row = []
        for a in np.linspace(0, 2 * math.pi, 33):
            half_x = np.interp(z, [-14, -9, -5, -1, 1, 3, 4.4, 5.2], [3.1, 3.2, 2.7, 1.75, 1.45, 1.4, 1.15, 0.35])
            half_y = np.interp(z, [-14, -9, -5, -1, 1, 3, 4.4, 5.2], [3.6, 3.7, 3.1, 2.1, 2.35, 2.75, 2.5, 1.2])
            cx, cy = np.interp(z, [-9, 0, 5], [0.1, 0, 0.05]), np.interp(z, [-9, 0, 5], [0.2, -0.2, -0.4])
            row.append(np.array([cx + half_x * math.cos(a), cy + half_y * math.sin(a), z]))
        body.append(row)
    body = np.array(body)
    body += 0.16 * noise.at(body, 2.4, 2)[..., None] * unit(body - body.mean(1, keepdims=True))
    fur.grid(body, lambda i, j: (j * 8, (zs[i] + 14.2) / 19.4 * (FUR[1] - 2)))
    for y, z, size in TOES:
        fur.grid(lump((0.1, y, z), (0.88 * size, 0.6 * size, 1.25 * size)),
                               lambda i, j, y=y: (j * 6 + 40 * (y + 3) % 160, FUR[1] - 90 + i * 9))
    # Claws: long, hooked to the palm, darker to the root.
    for y, z, size in TOES:
        claw = []
        for i in range(9):
            t = i / 8
            thick = 0.36 * size * (1 - t) ** 0.6 + 0.012
            hook = 0.95 * t ** 1.9 * size
            claw.append([np.array([0.22 + hook + thick * 1.25 * math.cos(b) * (1 - 0.5 * t), y * (1 + 0.1 * t) + 0.02 + thick * 0.72 * math.sin(b),
                                   z + 0.72 * size + 2.35 * size * t - 0.35 * t * t]) for b in np.linspace(0, 2 * math.pi, 10)])
        horn.grid(claw, lambda i, j: (j * 6, i * 15))
    pads = [((1.02, -0.4, 2.55), (0.62, 2.05, 1.15)), ((1.1, -0.95, 0.35), (0.42, 0.85, 0.6))]
    pads += [((0.72, y * 0.97, z + 0.25), (0.42, 0.42 * size, 0.62 * size)) for y, z, size in TOES]
    for middle, size in pads:
        horn.grid(lump(middle, size, 9, 14), lambda i, j: (66 + j * 4, i * 15))
    return fur, horn


def fur_picture():
    from PIL import Image, ImageDraw
    w, h = FUR
    rnd = np.random.default_rng(8)
    img = Image.new("RGB", (w, h), (52, 33, 21))
    d = ImageDraw.Draw(img)
    for _ in range(12000):
        x, y, long = rnd.uniform(0, w), rnd.uniform(-20, h), rnd.uniform(14, 34)
        c = np.array([128, 84, 51]) * rnd.uniform(0.4, 1.35)
        for shift in (-w, 0, w):
            d.line([(x + shift, y), (x + shift + rnd.normal(0, 2.2), y + long)], fill=tuple(c.astype(int)))
    return np.asarray(img, float) / 255.0


def horn_picture():
    w, h = HORN
    y, x = np.mgrid[0:h, 0:w] / np.array([h, w])[:, None, None]
    noise = Noise(3)
    n = noise.at(np.stack([x * 14, y * 1.2, x * 0], -1), 1.0, 3)[..., None]
    claw = np.array([84, 68, 52]) + (np.array([222, 206, 174]) - np.array([84, 68, 52])) * np.clip(y * 1.5 - 0.1, 0, 1)[..., None]
    claw = claw * (1 + 0.16 * n)
    g = noise.at(np.stack([x * 30, y * 30, x * 0], -1), 1.0, 2)[..., None]
    pad = np.array([58, 47, 43]) * (1 + 0.3 * g)
    return np.where(x[..., None] < 0.5, claw, pad) / 255.0


def make_bear():
    rig = original("bear")
    index = {b["name"]: b["index"] for b in rig.bones}
    motions = [rig.frames(s) for s in rig.sequences()]
    refs = [mesh["skinref"] for mesh in rig.meshes(rig.bodyparts[0]["models"][0])]
    shapes = paw()
    bones = []
    done = [([], [], [], []), ([], [], [], [])]
    for side in "RL":
        flip = np.diag([-1.0 if side == "L" else 1.0, 1.0, 1.0])
        arm, hand = index["Hands biped %s Forearm" % side], index["Hands biped %s Hand" % side]
        at = np.array(rig.bones[hand]["value"][:3])
        ladder = [arm]
        for share in FINE:
            rot = {None: np.zeros(3)}
            for i, (_, r) in enumerate(motions):
                rot[i] = [matrix_euler(turned(euler_matrix(f[hand]), share)) for f in r]
            bones.append(("%s wrist %d" % (side, share * 100), arm, {None: tuple(at), **{
                i: [tuple(at)] * len(r) for i, (_, r) in enumerate(motions)}}, rot))
            ladder.append(rig.numbones + len(bones) - 1)
        ladder.append(hand)
        for shape, (verts, ride, norms, tris) in zip(shapes, done):
            base = len(verts)
            for v, n in zip(shape.verts, shape.norms):
                v, n = flip @ np.array(v), flip @ np.array(n)
                step = int(round(np.clip((v[2] + 1.6) / 2.6, 0, 1) * 4))
                verts.append(tuple(v + at if step == 0 else v))
                norms.append(tuple(n))
                ride.append(ladder[step])
            for t in shape.tris:
                c = tuple((base + i, base + i, a, b) for i, a, b in t)
                tris.append(c if side == "L" else c[::-1])
    meshes = {i: (v, b, n, b, refs[i], t) for i, (v, b, n, t) in enumerate(done)}
    return rig.remake(*lighter(rig, bones, {refs[0]: indexed(fur_picture()), refs[1]: indexed(horn_picture())}, meshes))


LOOKS["bear"] = {"skin": [0, 1]}


def staves(m, look):
    """What this script must leave alone, to compare: the motions, and all that isn't skin or sleeve."""
    (sm,) = m.bodyparts[0]["models"]
    v, vb, n, nb = m.verts(sm), m.vert_bone(sm), m.norms(sm), m.norm_bone(sm)
    ours = look["skin"] + [look.get("sleeve")]
    skins = m.textures()
    kept = [(mesh["skinref"], skins[mesh["skinref"]],
             [(v[c[0]], vb[c[0]], n[c[1]], nb[c[1]], c[2:]) for t in m.tris(mesh) for c in t])
            for i, mesh in enumerate(m.meshes(sm)) if i not in ours]
    return kept


def check(name):
    was, now = original(name), mdl.Mdl(os.path.join(ROOT, "models", "hands", name + ".mdl"))
    same = staves(was, LOOKS[name]) == staves(now, LOOKS[name])
    same &= was.hitboxes() == now.hitboxes() and [t[:2] for t in was.textures()] == [t[:2] for t in now.textures()]
    same &= all(now.tris(m) for m in now.meshes(now.bodyparts[0]["models"][0]))
    same &= was.bones == now.bones[:was.numbones] and now.numbones <= 128
    same &= sum(len(now.tris(m)) for m in now.meshes(now.bodyparts[0]["models"][0])) <= BUDGET
    for a, b in zip(was.sequences(), now.sequences()):
        for x, y in zip(was.frames(a), now.frames(b)):
            same &= all(f == g[:was.numbones] for f, g in zip(x, y))
    return same


def main(argv):
    names = [a for a in argv if not a.startswith("--")] or list(LOOKS)
    if "--check" in argv:
        bad = [n for n in names if not check(n)]
        print("changed: " + ", ".join(bad) if bad else "every staff and every motion is the original's")
        return 1 if bad else 0
    for name in names:
        data = make(name)
        path = os.path.join(os.environ.get("OUT", os.path.join(ROOT, "models", "hands")), name + ".mdl")
        with open(path, "wb") as f:
            f.write(data)
        print("%s: %d KB" % (os.path.relpath(path, ROOT), len(data) // 1024))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
