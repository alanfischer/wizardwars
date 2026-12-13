#!/usr/bin/env python3
"""Turn an STL into a Blender-style map (maps/<name>.glb) the game loads like any .glb map.

  tools/stl_map.py "Swanky Duup.stl" stone.jpg maps/ww_swanky_duup.glb \
      --unit 0.75 --tile 10 --torches auto \
      --box=-109.5,21,6,-109,27,6.5 --spawn=-117.5,21.5,0.5 --spawn=-112.5,26.5,0.5

The STL carries only triangles, so the texture is box-projected: each face takes the image
from whichever axis its normal is nearest, repeating every --tile model units.

Torches are a fire env_sprite on a small stone sconce plus a `light` entity (which lights
players and models), the same pair ww_2fort uses. Their light on the level is baked here,
shadows included, into vertex colours: the render mesh is split into --cell-sized pieces so
the lighting has somewhere to live, and its material is unlit, the way a BSP lightmap is
final. Collision uses a hidden copy of the original low-poly mesh. --torches auto places
them along walls about --torch-spacing apart; x,y,z,wall entries (wall one of +x -x +y -y,
the direction of the wall the sconce hangs on) place them by hand.

Shadows are traced through a voxel grid at --voxel resolution, which suits blocky models
whose faces sit on that grid; the model is assumed axis-aligned (other faces are kept but
not split). STL axes are Z-up; every coordinate argument is in STL units, --spawn gives the
player's feet, and a fourth number, x,y,z,team, keeps the spawn to that team. --box x0,y0,z0,x1,y1,z1 adds a solid cuboid, for patching holes in the model.
--collapse x0,y0,z0,x1,y1,z1 is a trigger_multiple box: a player who walks into it stops, turns
round and falls as the screen goes black (the player_collapse entity), then respawns. It stays
armed, so it catches them again on every life.

Staircases (runs of narrow treads a uniform rise apart) get an invisible ramp along their
nosings in the collision mesh, since the player's round-bottomed hull won't step up a sharp
edge; --no-stair-ramps leaves them bare.
The texture must be PNG or JPEG (convert WebP first, e.g. `sips -s format jpeg`).
Needs numpy.
"""
import argparse
import json
import math
import struct

import numpy as np

SCALE_FACTOR = 0.025  # GameConsts.SCALE_FACTOR: metres per GoldSrc unit
# GoldSrc player origin is the hull centre, 36 units above the feet (InfoPlayerSpawn._Y_OFFSET).
SPAWN_Y_OFFSET = 36.0 * SCALE_FACTOR
TORCH_SPRITE = 'sprites/fire.spr'   # 32x96 px, additive, as ww_2fort hangs it
TORCH_SPRITE_SCALE = 0.25
TORCH_COLOR = np.array([1.0, 0.62, 0.32])
TORCH_LIGHT = '255 150 80 150'       # light entity: colour + GoldSrc brightness (range 150 units)
WALLS = {'+x': (0, 1), '-x': (0, -1), '+y': (1, 1), '-y': (1, -1)}


# ---------------------------------------------------------------- geometry in

def read_stl(path):
    d = open(path, 'rb').read()
    n = struct.unpack('<I', d[80:84])[0]
    if 84 + 50 * n == len(d):
        rec = np.dtype([('n', '<3f4'), ('v', '<9f4'), ('a', '<u2')])
        return np.frombuffer(d, dtype=rec, count=n, offset=84)['v'].reshape(n, 3, 3).astype(np.float64)
    vals = [float(x) for line in d.decode('ascii', 'replace').splitlines()
            if line.split()[:1] == ['vertex'] for x in line.split()[1:4]]
    return np.array(vals, dtype=np.float64).reshape(-1, 3, 3)


def box_tris(x0, y0, z0, x1, y1, z1):
    """12 outward-wound triangles of an axis-aligned cuboid."""
    c = [(x, y, z) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]  # index = x + 2y + 4z
    quads = [(0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4), (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)]
    out = []
    for a, b, cc, d in quads:
        out += [(c[a], c[b], c[cc]), (c[a], c[cc], c[d])]
    return np.array(out, dtype=np.float64)


def face_normals(T):
    n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])
    length = np.linalg.norm(n, axis=1)
    return n / np.where(length > 0, length, 1)[:, None], length > 0


# ---------------------------------------------------------------- voxels

class Voxels:
    def __init__(self, T, res):
        self.res = res
        lo = np.floor(T.reshape(-1, 3).min(0) / res) * res - res
        hi = np.ceil(T.reshape(-1, 3).max(0) / res) * res + res
        self.origin = lo
        self.shape = tuple(np.round((hi - lo) / res).astype(int))
        self.solid = self._fill(T)

    def _fill(self, T):
        """Column by column: solid from each downward-facing hit to the next upward-facing one."""
        res, (nx, ny, nz) = self.res, self.shape
        xs = self.origin[0] + res * (np.arange(nx) + .5)
        ys = self.origin[1] + res * (np.arange(ny) + .5)
        zs = self.origin[2] + res * (np.arange(nz) + .5)
        n, ok = face_normals(T)
        keep = ok & (np.abs(n[:, 2]) > 1e-9)
        X, Y = np.meshgrid(xs, ys, indexing='ij')
        P = np.stack([X.ravel(), Y.ravel()], 1)
        hits = {}
        for t, sg in zip(T[keep], np.sign(n[keep, 2])):
            a, b, c = t[:, :2]
            lo, hi = t[:, :2].min(0), t[:, :2].max(0)
            ix0, ix1 = np.searchsorted(xs, [lo[0], hi[0]])
            iy0, iy1 = np.searchsorted(ys, [lo[1], hi[1]])
            if ix0 >= ix1 or iy0 >= iy1:
                continue
            gx, gy = np.meshgrid(np.arange(ix0, ix1), np.arange(iy0, iy1), indexing='ij')
            idx = (gx * ny + gy).ravel()
            p = P[idx]

            def side(q, r):
                return (p[:, 0] - r[0]) * (q[1] - r[1]) - (q[0] - r[0]) * (p[:, 1] - r[1])
            d1, d2, d3 = side(a, b), side(b, c), side(c, a)
            inside = ~(((d1 < 0) | (d2 < 0) | (d3 < 0)) & ((d1 > 0) | (d2 > 0) | (d3 > 0)))
            idx, p = idx[inside], p[inside]
            M = np.linalg.inv(np.array([[a[0], b[0], c[0]], [a[1], b[1], c[1]], [1, 1, 1]]))
            w = M @ np.vstack([p.T, np.ones(len(p))])
            for i, z in zip(idx, (w * t[:, 2][:, None]).sum(0)):
                hits.setdefault(int(i), set()).add((round(float(z), 4), int(sg)))
        solid = np.zeros(self.shape, bool)
        for i, h in hits.items():
            ix, iy = divmod(i, ny)
            start = None
            for z, s in sorted(h):
                if s < 0:
                    start = z if start is None else start
                elif start is not None:
                    solid[ix, iy, (zs > start) & (zs < z)] = True
                    start = None
        return solid

    def index(self, p):
        return np.floor((np.asarray(p) - self.origin) / self.res).astype(int)

    def is_solid(self, p):
        i = self.index(p)
        ok = np.all((i >= 0) & (i < self.shape), axis=-1)
        out = np.zeros(i.shape[:-1], bool)
        j = i[ok]
        out[ok] = self.solid[j[:, 0], j[:, 1], j[:, 2]]
        return out

    def center(self, i):
        return self.origin + self.res * (np.asarray(i) + .5)


# ---------------------------------------------------------------- torches

def auto_torches(vox, height, spacing):
    """Wall spots `height` above indoor floors (air, roofed), greedily `spacing` apart."""
    S, r = vox.solid, vox.res
    air = ~S
    hk = int(round(height / r))
    clear = int(round(2.0 / r))   # torch needs this much air above it
    nz = S.shape[2]
    # roofed: some solid above the cell, so outdoor roofs get no torches
    roof = np.zeros_like(S)
    roof[:, :, :-1] = np.flip(np.logical_or.accumulate(np.flip(S[:, :, 1:], 2), 2), 2)
    floor = np.zeros_like(S)
    floor[:, :, 1:] = S[:, :, :-1] & air[:, :, 1:]
    cands = []
    for k in range(1, nz - hk - clear):
        f = floor[:, :, k] & roof[:, :, k] & air[:, :, k:k + hk + clear].all(2)
        if not f.any():
            continue
        t = k + hk
        for wall, (ax, sg) in WALLS.items():
            nb = np.roll(S[:, :, t], -sg, axis=ax) & np.roll(S[:, :, t - 2], -sg, axis=ax)
            xs, ys = np.nonzero(f & nb)
            for x, y in zip(xs, ys):
                c = vox.center((x, y, t))
                c[ax] += sg * (r / 2 - 0.6)   # wall face is half a cell away; hang 0.6 off it
                cands.append((c, wall))
    cands.sort(key=lambda cw: (round(cw[0][2], 2), round(cw[0][0], 2), round(cw[0][1], 2)))
    picked = []
    for c, wall in cands:
        if all(np.linalg.norm(c - p) >= spacing for p, _ in picked):
            picked.append((c, wall))
    return picked


def sconce(p, wall):
    """A small stone bracket under the flame, from the wall face out to the torch."""
    ax, sg = WALLS[wall]
    lo, hi = p - [0.22, 0.22, 0.75], p + [0.22, 0.22, -0.45]
    face = p[ax] + sg * 0.6
    lo[ax], hi[ax] = sorted((face, p[ax] - sg * 0.2))
    return box_tris(*lo, *hi)


# ---------------------------------------------------------------- stairs

def find_stairs(T, max_rise=0.75, min_steps=3, tol=1e-4):
    """Staircases: runs of narrow up-facing treads, each one rise above and one tread along
    from the last. Returns (span axis, span lo, span hi, run axis, [(run coord, z)...]) per
    staircase, the list being its nosings (the front edge of each tread) from the bottom up."""
    n, ok = face_normals(T)
    treads = set()
    for t in T[ok & (n[:, 2] > 0.999)]:
        lo, hi = t.min(0), t.max(0)
        d = hi[:2] - lo[:2]
        if 0.25 <= d.min() <= 3.0 and d.max() >= 1.0:
            treads.add(tuple(np.round([lo[2], lo[0], hi[0], lo[1], hi[1]], 4)))
    stairs = []
    for span in (0, 1):            # the axis a tread spans; the stair climbs along the other
        run = 1 - span
        groups = {}
        for z, x0, x1, y0, y1 in treads:
            r = ((x0, x1), (y0, y1))
            if r[span][1] - r[span][0] > r[run][1] - r[run][0]:
                groups.setdefault(r[span], []).append((z,) + r[run])
        for (s0, s1), steps in groups.items():
            steps.sort()
            used = set()
            for i, first in enumerate(steps):
                if i in used:
                    continue
                chain, d = [first], 0
                for j in range(i + 1, len(steps)):
                    z, a, b = steps[j]
                    pz, pa, pb = chain[-1]
                    rise = z - pz
                    if rise <= tol:
                        continue
                    if rise > max_rise + tol:
                        break
                    if len(chain) > 1 and abs(rise - (chain[1][0] - chain[0][0])) > tol:
                        continue
                    nd = -1 if abs(b - pa) < tol else 1 if abs(a - pb) < tol else 0
                    if nd and (d == 0 or nd == d):
                        chain.append(steps[j])
                        used.add(j)
                        d = nd
                if len(chain) >= min_steps:
                    # the nosing faces down the stair: the edge toward the step below
                    noses = [((b if d < 0 else a), z) for z, a, b in chain]
                    stairs.append((span, s0, s1, run, noses, d))
    return stairs


def stair_ramps(stairs):
    """An invisible slope over each staircase, along its nosings from the floor below to the
    floor above, for the collision mesh: a round-bottomed player hull meets a sharp step edge
    at too steep an angle to count it as a step, and stops dead against stairs it could climb."""
    tris = []
    for span, s0, s1, run, noses, d in stairs:
        rise = noses[1][1] - noses[0][1]
        tread = abs(noses[1][0] - noses[0][0])
        bottom = (noses[0][0] - d * tread, noses[0][1] - rise)
        top = (noses[-1][0] + d * tread, noses[-1][1] + rise)
        quad = []
        for (r, z), s in ((bottom, s0), (bottom, s1), (top, s1), (top, s0)):
            p = [0.0, 0.0, z]
            p[span], p[run] = s, r
            quad.append(p)
        q = np.array(quad)
        for tri in (q[[0, 1, 2]], q[[0, 2, 3]]):
            if np.cross(tri[1] - tri[0], tri[2] - tri[0])[2] < 0:
                tri = tri[[0, 2, 1]]
            tris.append(tri)
    return np.array(tris).reshape(-1, 3, 3)


# ---------------------------------------------------------------- render mesh

def _split(poly, i, c):
    lo, hi = [], []
    for k in range(len(poly)):
        p, q = poly[k], poly[(k + 1) % len(poly)]
        pi, qi = p[i] - c, q[i] - c
        (lo if pi <= 0 else hi).append(p)
        if pi == 0:
            hi.append(p)
        if (pi < 0 < qi) or (qi < 0 < pi):
            t = pi / (pi - qi)
            m = (p[0] + t * (q[0] - p[0]), p[1] + t * (q[1] - p[1]))
            lo.append(m)
            hi.append(m)
    return lo, hi


def _cut(poly, i, cell):
    vals = [p[i] for p in poly]
    out, rest = [], poly
    k = math.floor(min(vals) / cell) + 1
    while k * cell < max(vals) - 1e-9:
        lo, rest = _split(rest, i, k * cell)
        if len(lo) >= 3:
            out.append(lo)
        k += 1
    if len(rest) >= 3:
        out.append(rest)
    return out


def subdivide(T, cell):
    """Split every axis-aligned triangle on a global grid of `cell`, so neighbours split alike."""
    n, ok = face_normals(T)
    out = []
    for t, nn, good in zip(T, n, ok):
        if not good:
            continue
        a = int(np.argmax(np.abs(nn)))
        if abs(nn[a]) < 0.999:
            out.append(t)
            continue
        i, j = [k for k in range(3) if k != a]
        poly = [(p[i], p[j]) for p in t]
        for strip in _cut(poly, 0, cell):
            for piece in _cut(strip, 1, cell):
                for k in range(1, len(piece) - 1):
                    tri = np.empty((3, 3))
                    for row, q in enumerate((piece[0], piece[k], piece[k + 1])):
                        tri[row, i], tri[row, j], tri[row, a] = q[0], q[1], t[0][a]
                    out.append(tri)
    out = np.array(out)
    n2, ok2 = face_normals(out)
    area = np.linalg.norm(np.cross(out[:, 1] - out[:, 0], out[:, 2] - out[:, 0]), axis=1)
    return out[ok2 & (area > 1e-8)]


def box_uv(T, tile):
    n, _ = face_normals(T)
    uv = np.zeros(T.shape[:2] + (2,))
    a = np.argmax(np.abs(n), axis=1)
    for t in range(len(T)):
        ax, sgn = a[t], np.sign(n[t, a[t]])
        if ax == 0:
            iu, iv, s = 1, 2, sgn
        elif ax == 1:
            iu, iv, s = 0, 2, -sgn
        else:
            iu, iv, s = 0, 1, sgn
        uv[t, :, 0] = s * T[t, :, iu] / tile
        uv[t, :, 1] = T[t, :, iv] / tile
    return uv, n


def bake(P, N, torches, vox, radius, ambient, strength):
    """Per-vertex torchlight with voxel-traced shadows."""
    light = np.tile(np.asarray(ambient, float), (len(P), 1))
    start = P + N * (vox.res * 0.6)
    step = vox.res * 0.4
    for t in torches:
        v = t - P
        d = np.linalg.norm(v, axis=1)
        ndl = np.einsum('ij,ij->i', N, v) / np.maximum(d, 1e-6)
        sel = np.nonzero((d < radius) & (ndl > 0))[0]
        if len(sel) == 0:
            continue
        s, e = start[sel], t
        seg = e - s
        L = np.linalg.norm(seg, axis=1)
        steps = int(math.ceil(L.max() / step))
        blocked = np.zeros(len(sel), bool)
        for k in range(1, steps):
            f = np.minimum(k * step / np.maximum(L, 1e-6), 1.0)
            live = (k * step < L - vox.res * 0.5) & ~blocked
            if not live.any():
                break
            q = s[live] + seg[live] * f[live, None]
            blocked[np.nonzero(live)[0][vox.is_solid(q)]] = True
        lit = sel[~blocked]
        dd = d[lit] / radius
        fall = (1 - dd * dd) ** 2 / (1 + 6 * dd * dd)
        light[lit] += (strength * (0.25 + 0.75 * ndl[lit]) * fall)[:, None] * TORCH_COLOR
    # The flame lights its own sconce, whose faces mostly point away from it.
    for t in torches:
        near = np.linalg.norm(P - t, axis=1) < 1.2
        light[near] = np.maximum(light[near], 0.7 * TORCH_COLOR)
    # Scale overbright light down whole rather than clip each channel, which shifts the hue.
    peak = light.max(axis=1, keepdims=True)
    return light / np.maximum(peak, 1.0)


# ---------------------------------------------------------------- glTF out

def to_godot(p, unit):
    """STL Z-up -> glTF/Godot Y-up, model units -> metres."""
    p = np.asarray(p, float)
    return np.stack([p[..., 0], p[..., 2], -p[..., 1]], -1) * unit


class Glb:
    def __init__(self):
        self.blob = bytearray()
        self.views, self.accessors, self.meshes, self.nodes = [], [], [], []

    def _view(self, data, target=None):
        while len(self.blob) % 4:
            self.blob.append(0)
        v = {"buffer": 0, "byteOffset": len(self.blob), "byteLength": len(data)}
        if target:
            v["target"] = target
        self.blob += data
        self.views.append(v)
        return len(self.views) - 1

    def _acc(self, arr, kind, comp=5126, target=34962, minmax=False):
        dt = '<f4' if comp == 5126 else '<u4'
        a = {"bufferView": self._view(np.ascontiguousarray(arr, dt).tobytes(), target),
             "componentType": comp, "count": len(arr), "type": kind}
        if minmax:
            a["min"], a["max"] = arr.min(0).tolist(), arr.max(0).tolist()
        self.accessors.append(a)
        return len(self.accessors) - 1

    def mesh(self, name, pos, nrm, uv=None, col=None, idx=None, material=None):
        attrs = {"POSITION": self._acc(pos, "VEC3", minmax=True), "NORMAL": self._acc(nrm, "VEC3")}
        if uv is not None:
            attrs["TEXCOORD_0"] = self._acc(uv, "VEC2")
        if col is not None:
            attrs["COLOR_0"] = self._acc(col, "VEC3")
        prim = {"attributes": attrs}
        if idx is not None:
            prim["indices"] = self._acc(idx, "SCALAR", comp=5125, target=34963)
        if material is not None:
            prim["material"] = material
        self.meshes.append({"name": name, "primitives": [prim]})
        return len(self.meshes) - 1

    def node(self, **kw):
        self.nodes.append(kw)

    def write(self, path, image, mime):
        img_view = self._view(image)
        gl = {
            "asset": {"version": "2.0", "generator": "tools/stl_map.py"},
            "extensionsUsed": ["KHR_materials_unlit"],
            "scene": 0, "scenes": [{"nodes": list(range(len(self.nodes)))}],
            "nodes": self.nodes, "meshes": self.meshes,
            "materials": [
                {"name": "stone_baked", "extensions": {"KHR_materials_unlit": {}},
                 "pbrMetallicRoughness": {"baseColorTexture": {"index": 0},
                                          "metallicFactor": 0.0, "roughnessFactor": 1.0}},
                {"name": "collision", "pbrMetallicRoughness": {"metallicFactor": 0.0}},
            ],
            "textures": [{"source": 0, "sampler": 0}],
            "samplers": [{"wrapS": 10497, "wrapT": 10497, "magFilter": 9729, "minFilter": 9987}],
            "images": [{"bufferView": img_view, "mimeType": mime}],
            "buffers": [{"byteLength": len(self.blob)}],
            "bufferViews": self.views, "accessors": self.accessors,
        }
        js = json.dumps(gl).encode()
        js += b' ' * ((4 - len(js) % 4) % 4)
        while len(self.blob) % 4:
            self.blob.append(0)
        out = struct.pack('<III', 0x46546C67, 2, 12 + 8 + len(js) + 8 + len(self.blob))
        out += struct.pack('<II', len(js), 0x4E4F534A) + js
        out += struct.pack('<II', len(self.blob), 0x004E4942) + bytes(self.blob)
        open(path, 'wb').write(out)


def indexed(P, N, UV, C):
    """Weld vertices that share position and normal (their light and UV then agree too)."""
    key = np.round(np.hstack([P, N]) * 1000).astype(np.int64)
    _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True)
    return P[first], N[first], UV[first], C[first], inv.ravel().astype(np.uint32)


# ---------------------------------------------------------------- main

def floats(s, n):
    v = [float(x) for x in s.split(',')]
    if len(v) != n:
        raise argparse.ArgumentTypeError('expected %d comma-separated numbers: %s' % (n, s))
    return v


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('stl')
    ap.add_argument('texture', help='PNG or JPEG')
    ap.add_argument('out', help='maps/<name>.glb')
    ap.add_argument('--unit', type=float, default=0.75, help='metres per STL unit (default 0.75)')
    ap.add_argument('--tile', type=float, default=10.0, help='STL units per texture repeat (default 10)')
    ap.add_argument('--box', action='append', default=[], help='x0,y0,z0,x1,y1,z1 cuboid to add')
    ap.add_argument('--collapse', action='append', default=[], help='x0,y0,z0,x1,y1,z1 collapse trigger')
    ap.add_argument('--spawn', action='append', default=[],
                    help='x,y,z of a spawn (feet), or x,y,z,team for one only that team uses')
    ap.add_argument('--torches', default='auto', help="'auto', 'none', or x,y,z,wall;x,y,z,wall;...")
    ap.add_argument('--torch-height', type=float, default=3.0, help='above the floor (default 3)')
    ap.add_argument('--torch-spacing', type=float, default=9.0, help='auto torches apart (default 9)')
    ap.add_argument('--light-radius', type=float, default=13.0, help='torch reach (default 13)')
    ap.add_argument('--light-strength', type=float, default=1.5)
    ap.add_argument('--ambient', type=float, default=0.18)
    ap.add_argument('--no-stair-ramps', dest='stair_ramps', action='store_false',
                    help='leave staircases as bare steps in the collision mesh')
    ap.add_argument('--cell', type=float, default=1.0, help='lighting resolution (default 1)')
    ap.add_argument('--voxel', type=float, default=0.5, help='shadow-trace grid (default 0.5)')
    a = ap.parse_args()

    image = open(a.texture, 'rb').read()
    mime = 'image/png' if image[:4] == b'\x89PNG' else 'image/jpeg' if image[:2] == b'\xff\xd8' else None
    if mime is None:
        ap.error('texture must be PNG or JPEG')

    T = read_stl(a.stl)
    for b in a.box:
        T = np.concatenate([T, box_tris(*floats(b, 6))])
    vox = Voxels(T, a.voxel)

    if a.torches == 'auto':
        torches = auto_torches(vox, a.torch_height, a.torch_spacing)
    elif a.torches == 'none':
        torches = []
    else:
        torches = []
        for item in a.torches.split(';'):
            *xyz, wall = item.split(',')
            if wall not in WALLS:
                ap.error('torch wall must be one of %s' % ', '.join(WALLS))
            torches.append((np.array([float(v) for v in xyz]), wall))
    world = np.concatenate([T] + [sconce(p, w) for p, w in torches]) if torches else T

    R = subdivide(world, a.cell)
    uv, n = box_uv(R, a.tile)
    P = R.reshape(-1, 3)
    N = np.repeat(n, 3, axis=0)
    C = bake(P, N, [p for p, _ in torches], vox, a.light_radius, [a.ambient] * 3, a.light_strength)
    P, N, UV, C, idx = indexed(P, N, uv.reshape(-1, 2), C)

    name = a.out.rsplit('/', 1)[-1].rsplit('.', 1)[0]
    g = Glb()
    render = g.mesh(name, to_godot(P, a.unit), to_godot(N, 1.0), UV, C, idx, material=0)
    g.node(name=name, mesh=render, extras={"collide": False, "vertex_lit": True})
    stairs = find_stairs(T) if a.stair_ramps else []
    for span, s0, s1, run, noses, d in stairs:
        print('stairs: %d steps, %s %.1f..%.1f, z %.1f..%.1f' % (
            len(noses), 'xy'[span], s0, s1, noses[0][1], noses[-1][1]))
    solid = np.concatenate([world, stair_ramps(stairs)]) if stairs else world
    cn, _ = face_normals(solid)
    collide = g.mesh(name + "_collision", to_godot(solid.reshape(-1, 3), a.unit),
                     to_godot(np.repeat(cn, 3, axis=0), 1.0), material=1)  # the stairs' ramps too
    g.node(name=name + "_collision", mesh=collide, extras={"visible": False})
    for i, s in enumerate(a.spawn):
        v = s.split(',')
        if len(v) not in (3, 4):
            ap.error('--spawn takes x,y,z or x,y,z,team')
        p = to_godot(np.array([float(c) for c in v[:3]]), a.unit) + [0, SPAWN_Y_OFFSET, 0]
        ent = {"classname": "info_player_start"}
        if len(v) == 4:
            ent = {"classname": "info_player_teamspawn", "team_no": str(int(v[3]))}
        g.node(name="info_player_start_%d" % (i + 1), translation=p.tolist(), extras=ent)
    for i, (p, wall) in enumerate(torches):
        q = to_godot(p, a.unit).tolist()
        g.node(name="torch_%d" % (i + 1), translation=q,
               extras={"classname": "env_sprite", "model": TORCH_SPRITE, "scale": str(TORCH_SPRITE_SCALE),
                       "rendermode": "5", "renderamt": "255", "framerate": "10"})
        g.node(name="torch_light_%d" % (i + 1), translation=q,
               extras={"classname": "light", "_light": TORCH_LIGHT})
    for i, b in enumerate(a.collapse):
        lo, hi = np.array(floats(b, 6)[:3]), np.array(floats(b, 6)[3:])
        size = np.abs(to_godot(hi - lo, a.unit))
        target = "collapse_%d" % (i + 1)
        g.node(name="trigger_" + target, translation=to_godot((lo + hi) / 2, a.unit).tolist(),
               extras={"classname": "trigger_multiple", "target": target,
                       "size": "%.3f %.3f %.3f" % tuple(size)})
        g.node(name=target, translation=to_godot((lo + hi) / 2, a.unit).tolist(),
               extras={"classname": "player_collapse", "targetname": target})
    g.write(a.out, image, mime)
    print('%s: %d collision triangles, %d render triangles, %d torches, %d spawns' % (
        a.out, len(world), len(idx) // 3, len(torches), len(a.spawn)))


if __name__ == '__main__':
    main()
