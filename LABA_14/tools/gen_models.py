"""Generates the desk-scene OBJ/MTL assets with normals and UVs.

Every mesh is built from analytic primitives; triangle winding is corrected
against the supplied vertex normals, so the result is CCW for OpenGL.
Usage: python tools/gen_models.py
"""

import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MODELS = ROOT / "assets" / "models"
TEX = ROOT / "assets" / "textures"

TAU = math.pi * 2.0


# --------------------------------------------------------------------------
# Materials (texture file -> MTL values)
# --------------------------------------------------------------------------

MATERIALS = {
    "desk_wood":      dict(tex="desk_wood.png",      kd=(0.95, 0.88, 0.80), ks=(0.20, 0.18, 0.15), ns=28),
    "parquet":        dict(tex="floor_parquet.png",  kd=(0.95, 0.88, 0.80), ks=(0.12, 0.11, 0.10), ns=16),
    "plaster":        dict(tex="wall_plaster.png",   kd=(0.95, 0.94, 0.92), ks=(0.04, 0.04, 0.04), ns=8),
    "frame":          dict(tex="desk_wood.png",      kd=(0.55, 0.48, 0.40), ks=(0.18, 0.16, 0.14), ns=24),
    "laptop_body":    dict(tex="laptop_body.png",    kd=(0.92, 0.94, 1.00), ks=(0.55, 0.55, 0.60), ns=96),
    "laptop_keys":    dict(tex="laptop_keys.png",    kd=(0.90, 0.90, 0.95), ks=(0.20, 0.20, 0.22), ns=48),
    "laptop_screen":  dict(tex="laptop_screen.png",  kd=(0.00, 0.00, 0.00), ks=(0.00, 0.00, 0.00), ns=1,
                           ke=(1.30, 1.35, 1.50)),
    "mug_ceramic":    dict(tex="mug_ceramic.png",    kd=(0.96, 0.94, 0.90), ks=(0.45, 0.45, 0.45), ns=72),
    "coffee":         dict(tex="coffee.png",         kd=(0.85, 0.80, 0.75), ks=(0.05, 0.05, 0.05), ns=8),
    "paper_grid":     dict(tex="paper_grid.png",     kd=(1.00, 1.00, 1.00), ks=(0.02, 0.02, 0.02), ns=4),
    "paper_lined":    dict(tex="paper_lined.png",    kd=(1.00, 1.00, 1.00), ks=(0.02, 0.02, 0.02), ns=4),
    "cover_blue":     dict(tex="cover_blue.png",     kd=(0.80, 0.82, 0.90), ks=(0.08, 0.08, 0.10), ns=12),
    "cover_red":      dict(tex="cover_red.png",      kd=(0.88, 0.80, 0.80), ks=(0.08, 0.08, 0.10), ns=12),
    "pen_blue":       dict(tex="pen_blue.png",       kd=(0.85, 0.88, 1.00), ks=(0.60, 0.60, 0.65), ns=80),
    "marker_orange":  dict(tex="marker_orange.png",  kd=(1.00, 0.95, 0.88), ks=(0.35, 0.35, 0.35), ns=48),
    "metal_dark":     dict(tex="metal_dark.png",     kd=(0.85, 0.88, 0.92), ks=(0.85, 0.85, 0.88), ns=128),
    "lamp_metal":     dict(tex="lamp_metal.png",     kd=(0.90, 0.92, 0.95), ks=(0.70, 0.70, 0.72), ns=96),
    "lamp_inner":     dict(tex="lamp_inner.png",     kd=(1.00, 1.00, 0.96), ks=(0.10, 0.10, 0.10), ns=16),
    "bulb":           dict(tex="bulb.png",           kd=(1.00, 0.95, 0.85), ks=(0.00, 0.00, 0.00), ns=1,
                           ke=(2.20, 1.70, 1.00)),
}


# --------------------------------------------------------------------------
# Small vector helpers
# --------------------------------------------------------------------------

def add(a, b):
    return (a[0] + b[0], a[1] + b[1], a[2] + b[2])


def sub(a, b):
    return (a[0] - b[0], a[1] - b[1], a[2] - b[2])


def mul(a, s):
    return (a[0] * s, a[1] * s, a[2] * s)


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1],
            a[2] * b[0] - a[0] * b[2],
            a[0] * b[1] - a[1] * b[0])


def length(a):
    return math.sqrt(dot(a, a))


def normalize(a):
    n = length(a)
    if n < 1e-12:
        return (0.0, 1.0, 0.0)
    return mul(a, 1.0 / n)


def rot_x(v, angle):
    c, s = math.cos(angle), math.sin(angle)
    return (v[0], c * v[1] - s * v[2], s * v[1] + c * v[2])


# --------------------------------------------------------------------------
# OBJ builder with automatic winding
# --------------------------------------------------------------------------

class Builder:
    def __init__(self):
        self.positions = []
        self.normals = []
        self.uvs = []
        self.groups = []
        self.current = None

    def use(self, material):
        if self.current != material:
            self.groups.append([material, []])
            self.current = material

    def _vertex(self, p, n, uv):
        self.positions.append((float(p[0]), float(p[1]), float(p[2])))
        self.normals.append(normalize(n))
        self.uvs.append((float(uv[0]), float(uv[1])))
        return len(self.positions) - 1

    def tri(self, a, b, c):
        pa, na, ta = a
        pb, nb, tb = b
        pc, nc, tc = c

        g = cross(sub(pb, pa), sub(pc, pa))
        if length(g) < 1e-12:
            return

        hint = add(add(na, nb), nc)
        if length(hint) < 1e-9:
            hint = g
        if dot(g, hint) < 0.0:
            pb, pc = pc, pb
            nb, nc = nc, nb
            tb, tc = tc, tb

        ia = self._vertex(pa, na, ta)
        ib = self._vertex(pb, nb, tb)
        ic = self._vertex(pc, nc, tc)
        self.groups[-1][1].append((ia, ib, ic))

    def quad(self, a, b, c, d):
        self.tri(a, b, c)
        self.tri(a, c, d)


def box(b, center, size, material, uv_scale=1.0, xf=None, nxf=None):
    b.use(material)
    cx, cy, cz = center
    hx, hy, hz = size[0] * 0.5, size[1] * 0.5, size[2] * 0.5

    faces = [
        ((hx, 0, 0), (0, 0, -hz), (0, hy, 0), (1, 0, 0)),
        ((-hx, 0, 0), (0, 0, hz), (0, hy, 0), (-1, 0, 0)),
        ((0, hy, 0), (hx, 0, 0), (0, 0, -hz), (0, 1, 0)),
        ((0, -hy, 0), (hx, 0, 0), (0, 0, hz), (0, -1, 0)),
        ((0, 0, hz), (hx, 0, 0), (0, hy, 0), (0, 0, 1)),
        ((0, 0, -hz), (-hx, 0, 0), (0, hy, 0), (0, 0, -1)),
    ]

    for offset, u, v, n in faces:
        c = (cx + offset[0], cy + offset[1], cz + offset[2])
        p0 = sub(sub(c, u), v)
        p1 = sub(add(c, u), v)
        p2 = add(add(c, u), v)
        p3 = add(sub(c, u), v)
        uu = 2.0 * length(u) * uv_scale
        vv = 2.0 * length(v) * uv_scale
        if xf is not None:
            p0, p1, p2, p3 = xf(p0), xf(p1), xf(p2), xf(p3)
            n = nxf(n)
        b.quad((p0, n, (0, vv)), (p1, n, (uu, vv)),
               (p2, n, (uu, 0)), (p3, n, (0, 0)))


def plane(b, center, u, v, material, repeat=(1.0, 1.0), n=None,
          xf=None, nxf=None):
    b.use(material)
    if n is None:
        n = normalize(cross(u, v))
    p0 = sub(sub(center, u), v)
    p1 = sub(add(center, u), v)
    p2 = add(add(center, u), v)
    p3 = add(sub(center, u), v)
    if xf is not None:
        p0, p1, p2, p3 = xf(p0), xf(p1), xf(p2), xf(p3)
        n = nxf(n)
    rx, ry = repeat
    # v = 0 is the bottom of the image after the loader's vertical flip.
    b.quad((p0, n, (0, 0)), (p1, n, (rx, 0)),
           (p2, n, (rx, ry)), (p3, n, (0, ry)))


def axis_frame(p0, p1):
    w = normalize(sub(p1, p0))
    helper = (0.0, 1.0, 0.0) if abs(w[1]) < 0.9 else (1.0, 0.0, 0.0)
    u = normalize(cross(w, helper))
    v = cross(w, u)
    return w, u, v, length(sub(p1, p0))


def cylinder(b, p0, p1, radius, segments, material, cap0=False, cap1=False,
             uv_repeat=1.0, inward=False, segments_uv=None):
    b.use(material)
    w, u, v, h = axis_frame(p0, p1)
    if segments_uv is None:
        segments_uv = segments
    sign = -1.0 if inward else 1.0

    for i in range(segments):
        a0 = TAU * i / segments
        a1 = TAU * (i + 1) / segments
        r0 = add(mul(u, math.cos(a0)), mul(v, math.sin(a0)))
        r1 = add(mul(u, math.cos(a1)), mul(v, math.sin(a1)))
        n0 = mul(r0, sign)
        n1 = mul(r1, sign)

        q0 = add(p0, mul(r0, radius))
        q1 = add(p0, mul(r1, radius))
        q2 = add(p1, mul(r1, radius))
        q3 = add(p1, mul(r0, radius))

        t0 = i / segments * uv_repeat
        t1 = (i + 1) / segments * uv_repeat
        b.quad((q0, n0, (t0, 0.0)), (q1, n1, (t1, 0.0)),
               (q2, n1, (t1, uv_repeat)), (q3, n0, (t0, uv_repeat)))

    def cap(center, normal, r):
        rim = []
        for i in range(segments):
            a = TAU * i / segments
            d = add(mul(u, math.cos(a)), mul(v, math.sin(a)))
            rim.append((add(center, mul(d, r)), normal,
                        (0.5 + 0.5 * math.cos(a), 0.5 + 0.5 * math.sin(a))))
        c = (center, normal, (0.5, 0.5))
        for i in range(segments):
            b.tri(c, rim[i], rim[(i + 1) % segments])

    if cap0:
        cap(p0, mul(w, -1.0), radius)
    if cap1:
        cap(p1, w, radius)


def cone(b, p0, p1, r0, r1, segments, material, cap0=False, cap1=False,
         uv_repeat=1.0, inward=False):
    b.use(material)
    w, u, v, h = axis_frame(p0, p1)
    sign = -1.0 if inward else 1.0
    tilt = (r0 - r1) / max(h, 1e-6)

    rings = []
    for t, r in ((0.0, r0), (1.0, r1)):
        ring = []
        for i in range(segments):
            a = TAU * i / segments
            d = add(mul(u, math.cos(a)), mul(v, math.sin(a)))
            pos = add(add(p0, mul(w, h * t)), mul(d, r))
            normal = normalize(add(d, mul(w, -tilt)))
            ring.append((pos, mul(normal, sign), (i / segments * uv_repeat, t)))
        rings.append(ring)

    for i in range(segments):
        j = (i + 1) % segments
        b.quad(rings[0][i], rings[0][j], rings[1][j], rings[1][i])

    def cap(center, normal, r):
        rim = []
        for i in range(segments):
            a = TAU * i / segments
            d = add(mul(u, math.cos(a)), mul(v, math.sin(a)))
            rim.append((add(center, mul(d, r)), normal,
                        (0.5 + 0.5 * math.cos(a), 0.5 + 0.5 * math.sin(a))))
        c = (center, normal, (0.5, 0.5))
        for i in range(segments):
            b.tri(c, rim[i], rim[(i + 1) % segments])

    if cap0:
        cap(p0, mul(w, -1.0), r0)
    if cap1:
        cap(p1, w, r1)


def disc(b, center, radius, normal, segments, material, inward=False):
    b.use(material)
    w = normalize(normal)
    helper = (0.0, 1.0, 0.0) if abs(w[1]) < 0.9 else (1.0, 0.0, 0.0)
    u = normalize(cross(w, helper))
    v = cross(w, u)
    sign = -1.0 if inward else 1.0
    rim = []
    for i in range(segments):
        a = TAU * i / segments
        d = add(mul(u, math.cos(a)), mul(v, math.sin(a)))
        rim.append((add(center, mul(d, radius)), mul(w, sign),
                    (0.5 + 0.5 * math.cos(a), 0.5 + 0.5 * math.sin(a))))
    c = (center, mul(w, sign), (0.5, 0.5))
    for i in range(segments):
        b.tri(c, rim[i], rim[(i + 1) % segments])


def annulus(b, center, r_in, r_out, normal, segments, material):
    b.use(material)
    w = normalize(normal)
    helper = (0.0, 1.0, 0.0) if abs(w[1]) < 0.9 else (1.0, 0.0, 0.0)
    u = normalize(cross(w, helper))
    v = cross(w, u)

    for i in range(segments):
        a0 = TAU * i / segments
        a1 = TAU * (i + 1) / segments
        d0 = add(mul(u, math.cos(a0)), mul(v, math.sin(a0)))
        d1 = add(mul(u, math.cos(a1)), mul(v, math.sin(a1)))
        p0 = add(center, mul(d0, r_in))
        p1 = add(center, mul(d0, r_out))
        p2 = add(center, mul(d1, r_out))
        p3 = add(center, mul(d1, r_in))
        uv = [(0.5 + 0.5 * math.cos(a), 0.5 + 0.5 * math.sin(a)) for a in (a0, a1)]
        b.quad((p0, w, uv[0]), (p1, w, uv[0]), (p2, w, uv[1]), (p3, w, uv[1]))


def sphere(b, center, radius, segments, rings, material):
    b.use(material)
    grid = []
    for j in range(rings + 1):
        lat = -math.pi * 0.5 + math.pi * j / rings
        row = []
        for i in range(segments):
            lon = TAU * i / segments
            d = (math.cos(lat) * math.cos(lon), math.sin(lat), math.cos(lat) * math.sin(lon))
            row.append((add(center, mul(d, radius)), d, (i / segments, j / rings)))
        grid.append(row)

    for j in range(rings):
        for i in range(segments):
            k = (i + 1) % segments
            b.quad(grid[j][i], grid[j][k], grid[j + 1][k], grid[j + 1][i])


def torus_arc(b, center, ax, ay, tube, phi0, phi1, seg_phi, seg_tube, material):
    b.use(material)
    for i in range(seg_phi):
        p0 = phi0 + (phi1 - phi0) * i / seg_phi
        p1 = phi0 + (phi1 - phi0) * (i + 1) / seg_phi
        for j in range(seg_tube):
            q0 = TAU * j / seg_tube
            q1 = TAU * (j + 1) / seg_tube

            def point(phi, psi):
                ring = add(center, (ax * math.cos(phi), ay * math.sin(phi), 0.0))
                n_ring = (math.cos(phi), math.sin(phi), 0.0)
                n = add(mul(n_ring, math.cos(psi)), (0.0, 0.0, math.sin(psi)))
                p = add(ring, mul(n, tube))
                return p, n

            a = point(p0, q0)
            c = point(p1, q0)
            d = point(p1, q1)
            e = point(p0, q1)
            b.quad((a[0], a[1], (p0 / TAU, q0 / TAU)),
                   (e[0], e[1], (p0 / TAU, q1 / TAU)),
                   (d[0], d[1], (p1 / TAU, q1 / TAU)),
                   (c[0], c[1], (p1 / TAU, q0 / TAU)))


def lathe(b, profile, segments, material, uv_repeat=1.0):
    """profile: list of (r, y, nr, ny) from bottom to top."""
    b.use(material)
    for i in range(segments):
        a0 = TAU * i / segments
        a1 = TAU * (i + 1) / segments
        c0, s0 = math.cos(a0), math.sin(a0)
        c1, s1 = math.cos(a1), math.sin(a1)
        for k in range(len(profile) - 1):
            r0, y0, nr0, ny0 = profile[k]
            r1, y1, nr1, ny1 = profile[k + 1]
            p00 = (r0 * c0, y0, r0 * s0)
            p01 = (r1 * c0, y1, r1 * s0)
            p10 = (r0 * c1, y0, r0 * s1)
            p11 = (r1 * c1, y1, r1 * s1)
            n0 = normalize((nr0 * c0, ny0, nr0 * s0))
            n1 = normalize((nr1 * c0, ny1, nr1 * s0))
            u0 = i / segments * uv_repeat
            u1 = (i + 1) / segments * uv_repeat
            v0 = k / (len(profile) - 1)
            v1 = (k + 1) / (len(profile) - 1)
            b.quad((p00, n0, (u0, v0)), (p10, n0, (u1, v0)),
                   (p11, n1, (u1, v1)), (p01, n1, (u0, v1)))


# --------------------------------------------------------------------------
# Object models
# --------------------------------------------------------------------------

def make_desk(b):
    box(b, (0.0, 0.725, 0.0), (1.80, 0.05, 0.90), "desk_wood", uv_scale=1.2)
    for sx in (-1, 1):
        for sz in (-1, 1):
            box(b, (sx * 0.82, 0.35, sz * 0.38), (0.07, 0.70, 0.07), "desk_wood")
    box(b, (0.0, 0.66, 0.36), (1.56, 0.10, 0.04), "desk_wood")
    box(b, (0.0, 0.66, -0.36), (1.56, 0.10, 0.04), "desk_wood")
    box(b, (0.82, 0.66, 0.0), (0.04, 0.10, 0.68), "desk_wood")
    box(b, (-0.82, 0.66, 0.0), (0.04, 0.10, 0.68), "desk_wood")


def make_floor(b):
    plane(b, (0.0, 0.0, 0.0), (3.0, 0.0, 0.0), (0.0, 0.0, 3.0), "parquet",
          repeat=(6.0, 6.0), n=(0.0, 1.0, 0.0))


def make_wall(b):
    z = -0.57
    thick = 0.04

    def wall_box(x0, x1, y0, y1):
        box(b, ((x0 + x1) / 2, (y0 + y1) / 2, z),
            (x1 - x0, y1 - y0, thick), "plaster", uv_scale=0.7)

    wall_box(-2.0, -0.85, 0.0, 2.6)
    wall_box(-0.05, 2.0, 0.0, 2.6)
    wall_box(-0.85, -0.05, 0.0, 1.25)
    wall_box(-0.85, -0.05, 2.05, 2.6)

    # Window frame just in front of the wall.
    fz = -0.535
    for x in (-0.87, -0.03):
        box(b, (x, 1.65, fz), (0.05, 0.84, 0.05), "frame")
    for y in (1.23, 2.07):
        box(b, (-0.45, y, fz), (0.89, 0.05, 0.05), "frame")
    box(b, (-0.45, 1.21, -0.555), (0.95, 0.05, 0.15), "frame")


def make_laptop(b):
    box(b, (0.0, 0.011, 0.0), (0.34, 0.022, 0.24), "laptop_body", uv_scale=2.2)
    plane(b, (0.0, 0.0223, 0.015), (0.150, 0.0, 0.0), (0.0, 0.0, 0.065),
          "laptop_keys", n=(0.0, 1.0, 0.0))
    plane(b, (0.0, 0.0223, 0.088), (0.050, 0.0, 0.0), (0.0, 0.0, 0.022),
          "laptop_body", n=(0.0, 1.0, 0.0))

    hinge = (0.0, 0.022, -0.12)
    angle = math.radians(-15.0)

    def xf(p):
        local = (p[0], p[1], p[2])
        return add(hinge, rot_x(local, angle))

    def nxf(n):
        return rot_x(n, angle)

    box(b, (0.0, 0.11, 0.0), (0.34, 0.22, 0.012), "laptop_body",
        uv_scale=2.2, xf=xf, nxf=nxf)
    plane(b, (0.0, 0.11, 0.0070), (0.158, 0.0, 0.0), (0.0, 0.104, 0.0),
          "laptop_screen", n=(0.0, 0.0, 1.0), xf=xf, nxf=nxf)


def make_mug(b):
    h = 0.090
    r_out = 0.042
    r_in = 0.038

    cylinder(b, (0.0, 0.0, 0.0), (0.0, h, 0.0), r_out, 48, "mug_ceramic")
    cylinder(b, (0.0, h, 0.0), (0.0, 0.007, 0.0), r_in, 48, "mug_ceramic",
             inward=True)
    disc(b, (0.0, 0.007, 0.0), r_in, (0.0, 1.0, 0.0), 48, "mug_ceramic")
    annulus(b, (0.0, h, 0.0), r_in, r_out, (0.0, 1.0, 0.0), 48, "mug_ceramic")
    disc(b, (0.0, 0.074, 0.0), 0.037, (0.0, 1.0, 0.0), 48, "coffee")
    torus_arc(b, (0.048, 0.045, 0.0), 0.022, 0.030, 0.0055,
              math.radians(-100.0), math.radians(100.0), 20, 10, "mug_ceramic")


def notebook(b, page_x, page_z, y_edge, y_spine, paper_mat, cover_mat):
    box(b, (0.0, 0.0015, 0.0), (2 * page_x + 0.006, 0.003, 2 * page_z), cover_mat)
    box(b, (0.0, 0.0045, 0.0), (0.006, 0.006, 2 * page_z), cover_mat)
    b.use(paper_mat)

    for side in (-1, 1):
        x0 = 0.0 if side > 0 else -page_x
        x1 = page_x if side > 0 else 0.0
        nx, nz = 6, 8
        grid = []
        slope = (y_edge - y_spine) / page_x
        for j in range(nz + 1):
            z = -page_z + 2 * page_z * j / nz
            row = []
            for i in range(nx + 1):
                x = x0 + (x1 - x0) * i / nx
                t = abs(x) / page_x
                y = y_spine + (y_edge - y_spine) * t
                normal = normalize((-slope * (1 if side > 0 else -1), 1.0, 0.0))
                if side < 0:
                    normal = normalize((slope, 1.0, 0.0))
                row.append((x, y, z, normal))
            grid.append(row)

        for j in range(nz):
            for i in range(nx):
                a = grid[j][i]
                c = grid[j][i + 1]
                d = grid[j + 1][i + 1]
                e = grid[j + 1][i]
                # The top of the page texture faces away from the viewer.
                uv_a = (i / nx, 1.0 - j / nz)
                uv_c = ((i + 1) / nx, 1.0 - j / nz)
                uv_d = ((i + 1) / nx, 1.0 - (j + 1) / nz)
                uv_e = (i / nx, 1.0 - (j + 1) / nz)
                b.quad((a[:3], a[3], uv_a), (c[:3], c[3], uv_c),
                       (d[:3], d[3], uv_d), (e[:3], e[3], uv_e))


def make_notebook_a(b):
    notebook(b, 0.148, 0.105, 0.0060, 0.0100, "paper_grid", "cover_blue")


def make_notebook_b(b):
    notebook(b, 0.105, 0.074, 0.0055, 0.0090, "paper_lined", "cover_red")


def make_pen(b):
    cylinder(b, (-0.060, 0.0, 0.0), (0.060, 0.0, 0.0), 0.0050, 20, "pen_blue",
             cap0=True, cap1=True)
    cone(b, (-0.060, 0.0, 0.0), (-0.086, 0.0, 0.0), 0.0050, 0.0008, 20, "metal_dark")
    cylinder(b, (0.060, 0.0, 0.0), (0.096, 0.0, 0.0), 0.0055, 20, "pen_blue",
             cap0=True, cap1=True)
    box(b, (0.082, 0.0060, 0.0), (0.032, 0.0018, 0.0028), "metal_dark")


def make_marker(b):
    cylinder(b, (-0.060, 0.0, 0.0), (0.048, 0.0, 0.0), 0.0080, 24,
             "marker_orange", cap0=True, cap1=True)
    cone(b, (-0.060, 0.0, 0.0), (-0.078, 0.0, 0.0), 0.0080, 0.0022, 24,
         "marker_orange")
    cylinder(b, (0.048, 0.0, 0.0), (0.074, 0.0, 0.0), 0.0090, 24, "marker_orange",
             cap0=True, cap1=True)
    box(b, (0.066, 0.0092, 0.0), (0.020, 0.0015, 0.0035), "marker_orange")


def make_lamp(b):
    cylinder(b, (0.0, 0.0, 0.0), (0.0, 0.018, 0.0), 0.075, 40, "lamp_metal",
             cap1=True)
    elbow = (0.030, 0.230, -0.050)
    cylinder(b, (0.0, 0.018, 0.0), elbow, 0.008, 16, "lamp_metal")
    sphere(b, elbow, 0.012, 20, 12, "lamp_metal")

    top = (0.100, 0.350, -0.120)
    cylinder(b, elbow, top, 0.007, 16, "lamp_metal")
    sphere(b, top, 0.011, 20, 12, "lamp_metal")

    axis = normalize((0.35, -1.0, 0.15))
    shade_end = add(top, mul(axis, 0.080))
    cone(b, top, shade_end, 0.030, 0.070, 40, "lamp_metal")
    cone(b, shade_end, top, 0.066, 0.027, 40, "lamp_inner", inward=True)
    annulus(b, shade_end, 0.066, 0.070, axis, 40, "lamp_metal")
    sphere(b, add(shade_end, mul(axis, -0.020)), 0.018, 20, 12, "bulb")


BUILDERS = {
    "desk": make_desk,
    "floor": make_floor,
    "wall": make_wall,
    "laptop": make_laptop,
    "mug": make_mug,
    "notebook_a": make_notebook_a,
    "notebook_b": make_notebook_b,
    "pen": make_pen,
    "marker": make_marker,
    "lamp": make_lamp,
}


# --------------------------------------------------------------------------
# Writers
# --------------------------------------------------------------------------

def write_mtl(name, used):
    lines = [f"# {name}.mtl - generated by tools/gen_models.py", ""]
    for material in used:
        data = MATERIALS[material]
        kd = data.get("kd", (0.8, 0.8, 0.8))
        ks = data.get("ks", (0.0, 0.0, 0.0))
        ns = data.get("ns", 1.0)
        ke = data.get("ke")
        lines += [
            f"newmtl {material}",
            "Ka 0.35 0.35 0.35",
            f"Kd {kd[0]:.4f} {kd[1]:.4f} {kd[2]:.4f}",
            f"Ks {ks[0]:.4f} {ks[1]:.4f} {ks[2]:.4f}",
            f"Ns {ns:.1f}",
            "d 1.0",
            "illum 2",
        ]
        if ke:
            lines.append(f"Ke {ke[0]:.4f} {ke[1]:.4f} {ke[2]:.4f}")
        lines.append(f"map_Kd ../textures/{data['tex']}")
        lines.append("")
    return "\n".join(lines)


def write_obj(name, builder):
    path = MODELS / f"{name}.obj"
    with path.open("w", encoding="utf-8", newline="\n") as out:
        out.write(f"# {name}.obj - generated by tools/gen_models.py\n")
        out.write(f"mtllib {name}.mtl\n")
        out.write(f"o {name}\n")
        for p in builder.positions:
            out.write(f"v {p[0]:.6f} {p[1]:.6f} {p[2]:.6f}\n")
        for t in builder.uvs:
            out.write(f"vt {t[0]:.5f} {t[1]:.5f}\n")
        for n in builder.normals:
            out.write(f"vn {n[0]:.6f} {n[1]:.6f} {n[2]:.6f}\n")
        for material, faces in builder.groups:
            out.write(f"usemtl {material}\n")
            out.write("s 1\n")
            for a, b_, c in faces:
                out.write(f"f {a + 1}/{a + 1}/{a + 1} "
                          f"{b_ + 1}/{b_ + 1}/{b_ + 1} "
                          f"{c + 1}/{c + 1}/{c + 1}\n")
    used = [material for material, _ in builder.groups]
    (MODELS / f"{name}.mtl").write_text(write_mtl(name, used), encoding="utf-8")
    return len(builder.positions), sum(len(f) for _, f in builder.groups)


def check_obj(path):
    positions = []
    normals = []
    faces = []
    with path.open(encoding="utf-8", errors="replace") as handle:
        for line in handle:
            parts = line.split()
            if not parts:
                continue
            if parts[0] == "v":
                positions.append(tuple(map(float, parts[1:4])))
            elif parts[0] == "vn":
                normals.append(tuple(map(float, parts[1:4])))
            elif parts[0] == "f":
                idx = [int(token.split("/")[0]) - 1 for token in parts[1:]]
                for i in range(1, len(idx) - 1):
                    faces.append((idx[0], idx[i], idx[i + 1]))

    lo = [min(p[i] for p in positions) for i in range(3)]
    hi = [max(p[i] for p in positions) for i in range(3)]
    bad_normals = sum(1 for n in normals if abs(math.sqrt(dot(n, n)) - 1.0) > 1e-3)
    bad_winding = 0
    for a, b_, c in faces:
        pa, pb, pc = positions[a], positions[b_], positions[c]
        g = cross(sub(pb, pa), sub(pc, pa))
        if length(g) > 1e-12 and dot(g, normals[a]) < 0.0:
            bad_winding += 1
    return dict(vertices=len(positions), faces=len(faces),
                bbox=[round(hi[i] - lo[i], 4) for i in range(3)],
                bad_normals=bad_normals, bad_winding=bad_winding)


def main():
    MODELS.mkdir(parents=True, exist_ok=True)
    TEX.mkdir(parents=True, exist_ok=True)

    print("models:")
    for name, builder_fn in BUILDERS.items():
        builder = Builder()
        builder_fn(builder)
        verts, tris = write_obj(name, builder)
        info = check_obj(MODELS / f"{name}.obj")
        print(f"  {name:12s} v={verts:5d} tris={tris:5d} "
              f"bbox={info['bbox']} bad_n={info['bad_normals']} bad_w={info['bad_winding']}")


if __name__ == "__main__":
    main()
