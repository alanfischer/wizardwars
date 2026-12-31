#!/usr/bin/env python3
"""Gives the wizards other players see real hands: models/player/<class>.mdl.

    python3 tools/wizard_hands.py [NAME ...]     # write them
    python3 tools/wizard_hands.py --check        # the bones, motions and bodies are still the stock models'

A player's hand is one bone, so its fingers are posed here: the right one's about its class's own staff, as
models/staves has it, and the left one's at ease. They are hand_art.py's hands and forearms, simplified, in a
skin of their own that no team's colours touch. Bones and motions stay the stock models', and so do robes and
faces, but where a wizard would be over BUDGET: then what of them is never seen goes, and the flattest of the rest.
"""
import math
import os
import subprocess
import sys

import numpy as np
from scipy.optimize import least_squares

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hand_art as art
import mdl
from hand_art import FINGERS, MIRROR, halves, simplify, unit

ROOT = art.ROOT
STOCK = "c7358d9e"
BUDGET = 990  # a wizard's triangles, all told
HANDS = 250, 466  # of them the hands', with what's bare of the arms: at least, and at most
TIPS = {"Finger%d2" % f for f in FINGERS}
STOUT = 1.3  # these bodies' arms are thicker than a man's

# Where the stock models' bare skin is in their pictures: (texture, x0, y0, x1, y1). Sleeved: a wrist is all that shows.
SLEEVED = {"skin": [(1, 0, 205, 152, 252)], "from": 0.62}
LOOKS = {
    "fire": {"skin": [(0, 112, 104, 168, 168), (0, 188, 14, 256, 173)], "burns": True},
    "ice": {"skin": [(0, 100, 104, 148, 168), (0, 166, 46, 224, 173)], "from": -0.14},
    "lightning": {"skin": [(0, 98, 104, 146, 168), (0, 164, 10, 212, 173)]},
    "life": {"skin": [(0, 157, 188, 204, 251), (0, 202, 92, 248, 251)]},
    "wind": {"skin": [(0, 53, 70, 116, 124), (1, 186, 62, 256, 127)]},
    "earth": SLEEVED, "nature": SLEEVED, "archmage": SLEEVED,
    "death": {"skin": [(2, 0, 124, 256, 256)], "from": 0.62},
}


def original(name):
    path = "models/player/%s.mdl" % name
    return mdl.Mdl(path, subprocess.run(["git", "-C", ROOT, "show", "%s:%s" % (STOCK, path)],
                                        capture_output=True, check=True).stdout)


def shaft(name):
    """The staff in the right hand's own frame: a point of its middle, the way it runs, how thick it is."""
    m = mdl.Mdl(os.path.join(ROOT, "models", "staves", name + ".mdl"))
    world = m.rest_world()
    sm = m.bodyparts[0]["models"][0]
    v = np.array([mdl.xform(world[b], p) for p, b in zip(m.verts(sm), m.vert_bone(sm))])
    r, t = world[next(b["index"] for b in m.bones if b["name"] == "Bip01 R Hand")]
    v = (v - np.array(t)) @ np.array(r)
    middles, thick = [], []
    for z in (-1.0, 0.0, 1.0, 2.0):
        cut = []
        for mesh in m.meshes(sm):
            for tri in m.tris(mesh):
                p = [v[c[0]] for c in tri]
                for a, b in zip(p, p[1:] + p[:1]):
                    if (a[2] - z) * (b[2] - z) < 0:
                        cut.append(a + (b - a) * (z - a[2]) / (b[2] - a[2]))
        if cut:
            cut = np.array(cut)
            middles.append((cut.min(0) + cut.max(0)) / 2)
            thick.append((cut.max(0) - cut.min(0))[:2].mean() / 2)
    way = unit(middles[-1] - middles[0])
    return np.mean(middles, 0), way, float(np.mean(thick))


def about(axis, a):
    c, s = math.cos(a), math.sin(a)
    x, y, z = axis
    k = np.array([[0, -z, y], [z, 0, -x], [-y, x, 0]])
    return np.eye(3) + s * k + (1 - c) * k @ k


Z = np.array([0.0, 0, 1])


class Pose:
    """Where a hand's bones are in its Hand bone's frame, given how the wrist and the fingers are bent."""

    def __init__(self, fit):
        self.fit = fit

    def chain(self, f, bends, base):
        out = []
        r, p = base
        for i, seg in enumerate(art.SEGMENTS):
            n = "Finger%d%s" % (f, seg)
            p = r @ self.fit.offset[n] + p
            r = r @ self.fit.rel[n] @ bends[i]
            out.append((n, r, p))
        return out

    def points(self, f, chain):
        """Along a finger's bones: each one's middle and end."""
        out = []
        for i, (n, r, p) in enumerate(chain):
            end = chain[i + 1][2] if i < 2 else p + r[:, 0] * np.linalg.norm(self.fit.offset["Finger%d2" % f]) * 0.95
            out += [(p + end) / 2, end]
        return np.array(out)

    def grip(self, middle, way, thick):
        def off(p):
            d = p - middle
            return np.linalg.norm(d - np.outer(d @ way, way), axis=1)
        knuckles = np.array([self.fit.offset["Finger%d" % f] for f in (1, 2, 3, 4)])
        palm = np.concatenate([knuckles * (0.62, 1, 1), knuckles * (0.95, 1, 1)])

        # The wrist gives way until the staff lies in the palm.
        def wrist(v):
            r = about(Z, v[0]) @ about((0, 1.0, 0), v[1])
            p = palm @ r.T + (v[2], v[3], 0)
            far = off(p) - thick - 0.62
            inside = (p - middle) @ (r @ np.array([0, 1.0, 0]))  # the staff is on the palm's side
            return np.concatenate([far * 0.9, np.maximum(inside + thick, 0) * 2, [v[0] * 0.8 + 0.1, v[1] * 1.2, v[2] * 0.5, v[3] * 0.5]])
        v = least_squares(wrist, [-0.3, 0, 0, -0.3], bounds=([-0.75, -0.35, -1.2, -1.6], [0.2, 0.35, 0.8, 0.6])).x
        base = about(Z, v[0]) @ about((0, 1.0, 0), v[1]), np.array([v[2], v[3], 0.0])
        out = {"Hand": base}
        for f in (1, 2, 3, 4):
            def bent(a):
                return [about(Z, a[0]), about(Z, a[1]), about(Z, a[2])]

            def miss(a):
                far = off(self.points(f, self.chain(f, bent(a), base))) - thick - 0.36
                return np.concatenate([far * [0.5, 1, 1, 1, 1, 1], [0.15 * (a[2] - 0.7 * a[1]), 0.08 * (a[0] - 0.9)]])
            a = min((least_squares(miss, s, bounds=([-0.2, 0, 0], [1.6, 1.9, 1.4])) for s in ([0.6, 0.9, 0.5], [1.1, 1.2, 0.8])),
                    key=lambda s: s.cost).x
            out.update({n: (r, p) for n, r, p in self.chain(f, bent(a), base)})

        def thumb(a):
            return [about(Z, a[0]) @ about((0, 1.0, 0), a[1]) @ about((1.0, 0, 0), a[2]), about(Z, a[3]), about(Z, a[4])]

        def miss(a):
            far = off(self.points(0, self.chain(0, thumb(a), base))) - thick - 0.42
            return np.concatenate([np.where(far < 0, 2.5, 1) * far * [0.3, 0.6, 1, 1, 1, 1], 0.12 * np.array(a)])
        a = min((least_squares(miss, s, bounds=([-0.7, -0.8, -0.8, -0.2, -0.2], [0.9, 0.8, 0.8, 0.8, 1.2])) for s in ([0, 0, 0, .2, .3], [.4, .3, 0, .3, .5], [0, -.4, 0, .3, .5])),
                key=lambda s: s.cost).x
        out.update({n: (r, p) for n, r, p in self.chain(0, thumb(a), base)})
        return out

    def ease(self):
        """Loosely curled, the little finger the most."""
        base = np.eye(3), np.zeros(3)
        out = {"Hand": base}
        for f, a in ((1, (0.28, 0.42, 0.25)), (2, (0.42, 0.55, 0.32)), (3, (0.5, 0.62, 0.36)), (4, (0.52, 0.66, 0.38)), (0, (0.05, 0.18, 0.25))):
            out.update({n: (r, p) for n, r, p in self.chain(f, [about(Z, x) for x in a], base)})
        return out


def posed(fit, pose):
    """The skin with the hand in a pose: places, all from the upper arm, the elbow and wrist as at rest."""
    hand = fit.bind["Hand"]
    out = np.zeros_like(fit.placed)
    for i, n in enumerate(fit.human.names):
        r, p = fit.bind[n]
        if n in pose:
            a, b = pose[n]
            a, b = hand[0] @ a, hand[0] @ b + hand[1]
        else:
            a, b = r, p
        out += fit.human.weights[:, i:i + 1] * (((fit.placed - p) @ r) @ a.T + b)
    return out


def bare(m, name):
    """The stock model's skin, by mesh: which triangles, and what colour it is on the whole."""
    sm = m.bodyparts[0]["models"][0]
    bone = m.vert_bone(sm)
    limb = {b["index"] for b in m.bones if "Arm" in b["name"] or "Hand" in b["name"]}
    out, colours = {}, []
    skins = m.textures()
    for i, mesh in enumerate(m.meshes(sm)):
        _, _, w, h, rgb = skins[mesh["skinref"]]
        picture = np.frombuffer(rgb, np.uint8).reshape(h, w, 3)
        out[i] = set()
        for k, t in enumerate(m.tris(mesh)):
            s, r = np.mean([c[2] for c in t]), np.mean([c[3] for c in t])
            for tex, x0, y0, x1, y1 in LOOKS[name]["skin"]:
                if tex == mesh["skinref"] and x0 <= s <= x1 and y0 <= r <= y1 and all(bone[c[0]] in limb for c in t):
                    out[i].add(k)
                    colours += [picture[min(int(c[3]), h - 1), min(int(c[2]), w - 1)] for c in t]
                    colours.append(picture[min(int(r), h - 1), min(int(s), w - 1)])
    colours = np.array(colours, float)
    return {i: k for i, k in out.items() if k}, np.median(colours, 0)


def unseen(m, tris):
    """Which of a model's triangles something always covers, from every side in every one of several poses."""
    (sm,) = m.bodyparts[0]["models"]
    v, bone = np.array(m.verts(sm)), np.array(m.vert_bone(sm))
    t = np.array(tris)
    k = np.arange(72) + 0.5
    up, round_ = 1 - 2 * k / 72, 2 * math.pi * k / ((1 + 5 ** 0.5) / 2)
    ways = np.stack([np.cos(round_) * np.sqrt(1 - up * up), np.sin(round_) * np.sqrt(1 - up * up), up], 1)
    spots = np.array([(1 / 3, 1 / 3, 1 / 3), (.8, .1, .1), (.1, .8, .1), (.1, .1, .8), (.46, .46, .08), (.46, .08, .46), (.08, .46, .46)])
    hidden = np.ones(len(t), bool)
    for place in poses(m, v, bone):
        a, e1, e2 = place[t[:, 0]], place[t[:, 1]] - place[t[:, 0]], place[t[:, 2]] - place[t[:, 0]]
        which = np.nonzero(hidden)[0]
        points = np.einsum("sk,tkj->tsj", spots, place[t[which]]).reshape(-1, 3)
        own = np.repeat(which, len(spots))
        out = np.zeros(len(points), bool)
        for way in ways:
            left = np.nonzero(~out)[0]
            h = np.cross(way, e2)
            det = (e1 * h).sum(1)
            f = np.where(np.abs(det) > 1e-9, 1 / np.where(det == 0, 1, det), 0)
            d = points[left][:, None] - a[None]
            q = np.cross(d, e1[None])
            x, y, far = (d * h).sum(2) * f, (q @ way) * f, (q * e2).sum(2) * f
            hit = (f != 0) & (x >= 0) & (y >= 0) & (x + y <= 1) & (far > 1e-3)
            hit[np.arange(len(left)), own[left]] = False
            out[left[~hit.any(1)]] = True
        hidden[which[out.reshape(len(which), -1).any(1)]] = False
    return hidden


def poses(m, v, bone, count=10):
    """The model's vertices in some of its motions."""
    rnd = np.random.default_rng(1)
    moving = [s for s in m.sequences() if s["numframes"] > 1]
    out = []
    for i in np.linspace(0, len(moving) - 1, count):
        pos, rot = m.frames(moving[int(i)])
        f = int(rnd.integers(len(pos)))
        world = m.bone_world(pos[f], rot[f])
        r, p = np.array([w[0] for w in world]), np.array([w[1] for w in world])
        out.append(np.einsum("vij,vj->vi", r[bone], v) + p[bone])
    return np.array(out)


def trimmed(m, skin):
    """Each mesh's triangles without the skin, and few enough to leave the hands their least."""
    (sm,) = m.bodyparts[0]["models"]
    out = {i: [t for k, t in enumerate(m.tris(mesh)) if k not in skin.get(i, ())] for i, mesh in enumerate(m.meshes(sm))}
    most = BUDGET - HANDS[0]
    if sum(len(t) for t in out.values()) <= most:
        return out
    every = [(i, t) for i, tris in out.items() for t in tris]
    hidden = unseen(m, [[c[0] for c in t] for _, t in every])
    ids, uv, faces = {}, [], []
    for (i, t), gone in zip(every, hidden):
        if not gone:
            for c in t:  # a corner's normal is its own as much as its place in the picture
                if (i, c) not in ids:
                    ids[i, c] = len(uv)
                    uv.append(c[2:])
            faces.append((tuple(c[0] for c in t), tuple(ids[i, c] for c in t), i))
    corner = [c for _, c in ids]
    left = simplify(poses(m, np.array(m.verts(sm)), np.array(m.vert_bone(sm))), faces, np.array(uv, float), most)
    return {i: [tuple(corner[c] for c in cs) for _, cs, tag in left if tag == i] for i in out}


def make(name):
    look = dict(art.LOOKS[name])
    stock = original(name)
    (sm,) = stock.bodyparts[0]["models"]
    index = {b["name"]: b["index"] for b in stock.bones}
    skin, colour = bare(stock, name)
    look["tone"] = tuple(colour)
    human = art.Human(look["shape"])
    fit = art.Fit(human, art.original(name), look["girth"])
    canvas = art.Canvas(fit)
    pose = Pose(fit)

    # One vertex list for both sides; a corner's place in the picture is by its uv.
    uvi = human.corner_uvi
    uv = np.zeros((uvi.max() + 1, 2))
    uv[uvi.reshape(-1)] = canvas.uv.reshape(-1, 2)
    r2, p2 = fit.bind["Arm2"]
    along = ((fit.placed - p2) @ r2)[:, 0] / np.linalg.norm(fit.offset["Hand"])
    keep = np.array([along[q].min() >= LOOKS[name].get("from", -9) for q in human.faces])
    names = np.array(human.names)[human.weights.argmax(1)]
    body = trimmed(stock, skin)
    spare = min(BUDGET - sum(len(t) for t in body.values()), HANDS[1])
    staff = shaft(name)
    verts, ride, norms, tris = [], [], [], []
    for side in "RL":
        m = MIRROR if side == "L" else np.eye(3)
        place = posed(fit, pose.grip(*staff) if side == "R" else pose.ease())
        normal = art.smooth_normals(place, human.faces)
        if (normal * (place - place.mean(0))).sum() < 0:
            normal = -normal
        kept = halves(human.faces[keep], uvi[keep])
        weigh = np.array([4.0 if all(names[v] in TIPS for v in f[0]) else 1.0 for f in kept])
        if side == "R":  # what lies against the staff can't be seen
            corners = place[np.array([f[0] for f in kept])]
            face = unit(normal[np.array([f[0] for f in kept])].mean(1))
            hand = fit.bind["Hand"]
            off = (corners.mean(1) - hand[1]) @ hand[0] - staff[0]
            off = (off - np.outer(off @ staff[1], staff[1])) @ hand[0].T
            far = np.linalg.norm(off, axis=1)
            weigh[((face * off).sum(1) < -0.6 * far) & (far < staff[2] + 1)] *= 0.15
        left = simplify(place[None], kept, uv, spare // 2, weigh[None])
        seen = {}
        for t, c, _ in left:
            corner = []
            for v, u in zip(t, c):
                if v not in seen:
                    n = names[v] if names[v] in ("Arm1", "Arm2") else "Hand"
                    r, p = fit.bind[n]
                    p_, n_ = (place[v] - p) @ r, normal[v] @ r
                    if n != "Hand":  # as long as the player's own arm, whose elbow and wrist are closer
                        child = "Bip01 %s %s" % (side, "Hand" if n == "Arm2" else "Arm2")
                        ours = np.linalg.norm(stock.bones[index[child]]["value"][:3])
                        p_ = p_ * (ours / np.linalg.norm(fit.offset["Hand" if n == "Arm2" else "Arm2"]), 1, 1)
                        p_[1:] *= STOUT + (1 - STOUT) * np.clip(along[v] * 1.6 - 0.6, 0, 1)
                    seen[v] = len(verts)
                    verts.append(tuple(p_ @ m))
                    norms.append(tuple(n_ @ m))
                    ride.append(index["Bip01 %s %s" % (side, n)])
                corner.append((seen[v], seen[v], int(round(uv[u][0] / 2)), int(round(uv[u][1] / 2))))
            tris.append(tuple(corner if side == "L" else corner[::-1]))

    old = (stock.verts(sm), stock.vert_bone(sm), stock.norms(sm), stock.norm_bone(sm))
    meshes = {}
    had = stock.meshes(sm)
    for i, left in body.items():
        vs, ns = sorted({c[0] for t in left for c in t}), sorted({c[1] for t in left for c in t})
        va, na = {v: k for k, v in enumerate(vs)}, {n: k for k, n in enumerate(ns)}
        meshes[i] = ([old[0][v] for v in vs], [old[1][v] for v in vs], [old[2][n] for n in ns], [old[3][n] for n in ns],
                     had[i]["skinref"], [tuple((va[c[0]], na[c[1]], c[2], c[3]) for c in t) for t in left])
    meshes[len(had)] = (verts, ride, norms, ride, stock.numtextures, tris)
    picture = art.picture(canvas, look)
    picture = np.clip(picture * (colour / 255.0 / picture[canvas.inside].mean(0)), 0, 1)  # as light as his face
    if LOOKS[name].get("burns"):  # up his arms, as the stock model has them
        at = canvas.place * (0.3, 1, 1)
        burn = np.clip((np.abs(art.Noise(4).at(at, 1.1, 3)) * -7 + 0.75), 0, 1) * np.clip(-canvas.place[..., 0] / 1.5, 0, 1)
        picture = picture + (np.array([74, 48, 38]) / 255.0 - picture) * 0.7 * burn[..., None]
    near = art.indexed(picture, canvas.inside)  # its edges run out before it is made smaller
    whole = np.frombuffer(near[3], np.uint8).reshape(256, 3)[np.frombuffer(near[2], np.uint8)].reshape(near[1], near[0], 3) / 255.0
    whole[canvas.inside] = picture[canvas.inside]
    small = whole.reshape(near[1] // 2, 2, near[0] // 2, 2, 3).mean((1, 3))
    return stock.remake([], {stock.numtextures: art.indexed(small) + ("skin.bmp",)}, meshes)


def check(name):
    """Bones, motions and pictures are as they were. So are the triangles but the skin's, or if some had to
    go, what is left has only corners there were."""
    was, now = original(name), mdl.Mdl(os.path.join(ROOT, "models", "player", name + ".mdl"))
    same = was.bones == now.bones and was.hitboxes() == now.hitboxes() and was.textures() == now.textures()[:-1]
    for a, b in zip(was.sequences(), now.sequences()):
        same &= was.frames(a) == now.frames(b)

    def drawn(m, gone):
        sm = m.bodyparts[0]["models"][0]
        v, vb, n, nb = m.verts(sm), m.vert_bone(sm), m.norms(sm), m.norm_bone(sm)
        return [(mesh["skinref"], sorted(tuple((v[c[0]], vb[c[0]], n[c[1]], nb[c[1]], c[2:]) for c in t)
                                         for k, t in enumerate(m.tris(mesh)) if k not in gone.get(i, ())))
                for i, mesh in enumerate(m.meshes(sm))]
    old, new = drawn(was, bare(was, name)[0]), drawn(now, {})
    same &= sum(len(t) for _, t in new) <= BUDGET and all(t for _, t in new)
    if sum(len(t) for _, t in old) <= BUDGET - HANDS[0]:
        return same and old == new[:-1]
    return same and [r for r, _ in old] == [r for r, _ in new[:-1]] and all(
        {c for t in b for c in t} <= {c for t in a for c in t} for (_, a), (_, b) in zip(old, new))


def main(argv):
    names = [a for a in argv if not a.startswith("--")] or list(LOOKS)
    if "--check" in argv:
        bad = [n for n in names if not check(n)]
        print("changed: " + ", ".join(bad) if bad else "bones and motions are the stock models', and the bodies are theirs, whole or trimmed")
        return 1 if bad else 0
    to = os.environ.get("OUT", os.path.join(ROOT, "models", "player"))
    for name in names:
        data = make(name)
        with open(os.path.join(to, name + ".mdl"), "wb") as f:
            f.write(data)
        m = mdl.Mdl("", data)
        count = [len(m.tris(x)) for x in m.meshes(m.bodyparts[0]["models"][0])]
        print("%s: %d triangles, %d of them hands" % (name, sum(count), count[-1]))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
