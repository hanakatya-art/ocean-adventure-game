"""A three-masted carrack with ten damage sectors and movable ordnance."""

from math import cos, pi, sin

import numpy as np
from geometry import TAU, Model, patch_board, rgb

OAK, DARK, RAIL, GILT = "ad6e42", "4a291b", "d39856", "eabd6c"
BLUE, RED, IRON, ROPE = "194758", "b83829", "424649", "97734e"
BRASS, INK = "d39d5a", "1a2f41"
GUN_X = (-2.8, 1.38, 5.52)
LIMITS = [-10, -5.6, -1.2, 3.2, 7.62, 11.2]


def beam(a, b, w=0.09, h=0.1, col=OAK, mat="Oak"):
    m.beam(a, b, w, h, mat, col)


def rope(a, b, size=0.024, sag=0.0, color=ROPE):
    path = (
        [a, b]
        if not sag
        else [
            (1 - t) * np.array(a) + t * np.array(b) - [0, 0, sag * 4 * t * (1 - t)]
            for t in np.linspace(0, 1, 10)
        ]
    )
    m.tube(path, size, "Hemp", color, 6)


def ring(x, y, z, rad, size, col=BRASS, mat="Bronze"):
    m.tube([[x + rad * cos(t), y + rad * sin(t), z] for t in np.linspace(0, TAU, 24)], size, mat, col, 7)


def sheer(x):
    return 2.04 + 0.98 * (max(-x - 3, 0) / 7) ** 2 + 0.85 * (max(x - 4, 0) / 7.2) ** 2


def breadth(x):
    return 3.29 * (1 - 0.29 * (max(-x, 0) / 10) ** 2.4 - 0.991 * (max(x, 0) / 11.2) ** 2.65)


def deck(x):
    return sheer(x) + (1.78 if x < -5.6 else 0.79 if x > 7.62 else 0)


def boards(start, end):
    m.group = "Deckboards"
    span = np.linspace(start, end, 59)
    m.grid([[(x, side * breadth(x), deck(x) - 0.017) for x in span] for side in (-1, 1)], "Cord", "2c211a")
    # Each board is bevelled separately. Stagger joints and grain across courses.
    for i in range(28):
        y0 = (i - 14) * 0.236 + 0.003
        maxw = max(abs(y0), abs(y0 + 0.23)) - 0.23
        lo, hi = start, end
        if maxw > 0:
            lo = max(lo, -10 * ((1 - maxw / 3.29) / 0.29) ** (1 / 2.4))
            hi = min(hi, 11.2 * ((1 - maxw / 3.29) / 0.991) ** (1 / 2.65))
        if lo >= hi:
            continue
        at = lo
        while at < hi - 0.026:
            until = min(at + rng.uniform(2.5, 4.4) - (i % 4) * 0.49 * (at == lo), hi)
            xx = np.linspace(at + 0.003, until - 0.003, max(3, int((until - at) * 3)))
            wide = np.array([breadth(x) for x in xx])
            yy = np.clip(y0 + np.array([0, 0.006, 0.014, 0.216, 0.224, 0.23])[:, None], -wide, wide)
            z = np.array([deck(x) for x in xx]) - np.array([0.008, 0.001, 0, 0, 0.001, 0.008])[:, None]
            px = np.broadcast_to(xx, z.shape)
            uv = np.stack([px / 3.4 + rng.random(), yy / 0.64 + rng.random()], -1)
            shade = 1 - 0.24 * np.exp(-np.maximum(0, wide - abs(yy)) * 5)
            col = rgb("c69469") * rng.uniform(0.64, 1.18) * shade[..., None]
            m.grid(
                np.stack((px, yy, z), -1),
                "Deck",
                col,
                uv,
                norm=np.broadcast_to([0.0, 0.0, 1.0], z.shape + (3,)),
            )
            if until - at > 0.24:
                for py in (y0 + 0.045, y0 + 0.187):
                    x = at + 0.086
                    if abs(py) < breadth(x) - 0.025:
                        m.rod(
                            [x, py, deck(x) - 0.005], [x, py, deck(x) + 0.003], 0.012, "Bronze", "554435", 6
                        )
            at = until


def hull():
    m.group = "Hull"
    rings = [
        (-2.2, 0.025),
        (-1.89, 0.30),
        (-1.44, 0.63),
        (-0.71, 0.87),
        (-0.02, 0.976),
        (0.36, 1.0),
        (0.71, 1.016),
        (1.1, 1.02),
        (1.43, 1.015),
        (1.79, 1.007),
        (2.04, 1),
    ]

    def plank(x, n, side):
        h, r = rings[n]
        k = (1 - max(0, min(1, (h + 2.2) / 3))) ** 2
        return [
            x + k * (max(0, -x - 5) * 0.4 - max(0, x - 6) * 0.32),
            side * breadth(x) * r,
            h + (sheer(x) - 2.04) * min(1, (h + 2.2) / 2.2),
        ]

    for side in (1, -1):
        for ix, (xa, xb) in enumerate(zip(LIMITS, LIMITS[1:])):
            slot = ix + (5 if side < 0 else 0)
            xs = np.linspace(xa, xb, 17)
            skin, wreck = f"Skin{slot}", f"Wreck{slot}"
            for j in range(len(rings) - 1):
                q = np.array([[plank(x, i, side) for x in xs] for i in (j, j + 1)])
                col = rgb("39291e" if j < 3 else "874328" if j < 6 else "a05e37") * rng.uniform(0.78, 1.08)
                uv = q[:, :, [0, 2]] / [3.6, 0.87]
                m.group = skin if 5 <= j <= 8 else "Hull"
                m.grid(q, "Oak", col, uv, flip=side == 1)
                m.tube(q[0], 0.044 if j == 6 else 0.022, "Oak", DARK, 6)
                if 5 <= j <= 8:
                    m.group = wreck
                    inside = q.copy()
                    inside[:, :, 1] *= 0.84
                    m.grid(inside, "Oak", "251813", uv, flip=side == 1)
                    for k in (-1, 1):
                        ids = slice(0, 6 + j % 2) if k < 0 else slice(11 - j % 2, None)
                        frag = q[:, ids].copy()
                        end = -1 if k < 0 else 0
                        frag[j % 2, end, 0] -= 0.17 * k
                        frag[1 - j % 2, end, 1] += 0.105 * side
                        m.grid(frag, "Oak", col * 0.61, uv[:, ids], flip=side == 1)
                        beam(frag[0, end], frag[1, end], 0.082, 0.052, "d19153")
                        for t in (0.28, 0.63):
                            p = frag[0, end] * (1 - t) + frag[1, end] * t
                            m.rod(
                                p,
                                p + [-k * 0.18, side * 0.116, t * 0.081],
                                [0.051, 0.007],
                                "Oak",
                                "d39657",
                                5,
                            )
            m.group = "Hull"
            for x in (xs[2], xs[-3]):
                m.tube([plank(x, i, side) for i in range(3, len(rings))], 0.066, "Oak", "6c402c", 7)
            for level, sz, col in [
                (0, 0.135, DARK),
                (0.10, 0.048, GILT),
                (-0.38, 0.058, RAIL),
                (-1.68, 0.085, DARK),
            ]:
                m.tube(
                    [(x, side * (breadth(x) * 1.01 + 0.026), sheer(x) + level) for x in xs],
                    sz,
                    "Paint",
                    col,
                    8,
                )
            # The hull-mounted patch clears these portholes.
            for x in (xs[3], xs[-4]):
                m.group = skin
                y = side * (breadth(x) * 1.016 + 0.05)
                z = sheer(x) - 0.94
                angle = np.arctan(side * (breadth(x + 0.1) - breadth(x - 0.1)) / 0.2)
                for dy, dz, sz, mat, col in [
                    (0, 0, [0.48, 0.106, 0.46], "Oak", DARK),
                    (0.04, 0, [0.36, 0.138, 0.34], "Paint", "181613"),
                    (0.07, 0.26, [0.53, 0.22, 0.07], "Oak", OAK),
                ]:
                    m.box([x, y + side * dy, z + dz], sz, mat, col, angle)
            m.group = "Hull"
            if ix in (0, 4):
                xx = np.linspace(xa if ix == 0 else xa + 0.001, xb if ix == 4 else xb - 0.001, 18)
                for p, q in zip(np.linspace(0, 1, 6), np.linspace(0.2, 1, 5)):
                    rows = [
                        [(x, side * breadth(x), sheer(x) + r * (deck(x) - sheer(x))) for x in xx]
                        for r in (p, q)
                    ]
                    m.grid(
                        rows,
                        "Paint",
                        BLUE if not raider else "793525",
                        np.array(rows)[:, :, [0, 2]] / [2.0, 1.0],
                        flip=side == 1,
                    )
                for x in xx[::3]:
                    beam([x, side * breadth(x), sheer(x)], [x, side * breadth(x), deck(x)], 0.14, 0.11, DARK)
                if ix == 0:
                    for x in [-9.36, -8.48, -7.60, -6.72]:
                        y = side * (breadth(x) + 0.06)
                        z = sheer(x) + 0.87
                        m.box([x, y, z], [0.54, 0.13, 0.73], "Oak", DARK)
                        m.box([x, y + side * 0.08, z], [0.44, 0.108, 0.61], "Glass", "ffc16b")
                        m.box([x, y + side * 0.14, z], [0.05, 0.032, 0.65], "Bronze", BRASS)
                        m.box([x, y + side * 0.14, z], [0.45, 0.032, 0.055], "Bronze", BRASS)
            # Open gunports keep the muzzle clear throughout its arc.
            a, b = xa + 0.001, xb - 0.001
            battery = 1 <= ix <= 3
            lower, upper = (
                (GUN_X[ix - 1] - 1.42, GUN_X[ix - 1] + 1.42)
                if battery
                else (a + (b - a) * 0.25, a + (b - a) * 0.75)
            )
            for seg, (start, end) in enumerate(((a, lower), (lower, upper), (upper, b))):
                m.group = skin if seg == 1 else "Hull"
                span = np.linspace(start, end, 8)
                open_port = battery and seg == 1
                sill = 0.255 if open_port else 0.47
                wall = [[(x, side * breadth(x), deck(x) + z) for x in span] for z in (-0.04, sill)]
                m.grid(
                    wall,
                    "Paint",
                    BLUE if not raider else "8d392a",
                    np.array(wall)[:, :, [0, 2]] / [2, 0.57],
                    flip=side == 1,
                )
                for z, width, c in [(0.05, 0.057, BRASS), (sill, 0.055 if open_port else 0.092, RAIL)] + (
                    [] if open_port else [(0.89, 0.063, GILT)]
                ):
                    m.tube([(x, side * breadth(x), deck(x) + z) for x in span], width, "Oak", c, 8)
                if not open_port:
                    for x in np.linspace(start, end, max(2, int((end - start) / 0.88) + 1)):
                        y = side * breadth(x)
                        beam([x, y, deck(x)], [x, y, deck(x) + 0.91], 0.105, 0.105, DARK)
                        m.box([x, y, deck(x) + 0.9], [0.157, 0.154, 0.081], "Bronze", BRASS)
                for x in span[1::3]:
                    y = side * (breadth(x) + 0.028)
                    z = deck(x) + 0.55 * sill
                    m.rod([x, y, z], [x, y + 0.049 * side, z], 0.038, "Bronze", GILT, 8)
            m.group = wreck
            for x, k in [(lower, 1), (upper, -1)]:
                for dz in [0.08, 0.22] if battery else [0.13, 0.37, 0.89]:
                    beam(
                        [x, side * breadth(x), deck(x) + dz],
                        [x + k * (0.19 + dz * 0.25), side * (breadth(x) + k * 0.18), deck(x) + dz * 0.68],
                        0.085,
                        0.083,
                        "b87940",
                    )
    m.group = "Hull"
    for x in (-10, 11.2):
        p = [[plank(x, j, s) for s in (-1, 1)] for j in range(len(rings))]
        m.grid(p, "Oak", "864229", np.array(p)[:, :, [1, 2]], flip=x < 0)
        m.tube([plank(x, j, 1) for j in range(len(rings))], 0.13, "Oak", DARK, 8)
    m.box([-10.51, 0, 0.31], [0.86, 0.19, 3.74], "Oak", "88472c")
    beam([-10.21, 0, 3.41], [-10.21, 0, -1.87], 0.29, 0.31, DARK)
    for a, b in [(-10.0, -5.601), (-5.6, 7.62), (7.621, 11.2)]:
        boards(a, b)


def barrel(x, y, size=0.86):
    z = deck(x)
    h = size
    pos = [0, 0.08, 0.29, 0.49, 0.72, 0.92, 1]
    rad = [0.308, 0.314, 0.344, 0.352, 0.344, 0.314, 0.308]
    m.tube([[x, y, z + h * t] for t in pos], np.array(rad) * h, "Oak", "ac7341", 14, True)
    for t, r in [(0.057, 0.318), (0.25, 0.349), (0.74, 0.349), (0.95, 0.317)]:
        m.rod([x, y, z + h * (t - 0.028)], [x, y, z + h * (t + 0.028)], h * r, "Bronze", IRON, 14)
    ring(x, y, z + h, h * 0.294, 0.019, DARK, "Oak")
    m.rod([x + 0.098, y, z + h], [x + 0.098, y, z + h + 0.02], 0.032, "Oak", DARK, 8)


def cannon(g):
    x = GUN_X[g % 3]
    s = 1 if g < 3 else -1
    y = s * (breadth(x) - 0.88)
    z = deck(x)

    def point(vertical, height=0, side=0):
        return [x + side, y + vertical * s, z + height]

    m.group = f"Carriage{g}"
    m.box(point(-0.083, 0.32), [0.53, 1.32, 0.16], "Oak", "754126")
    for k in (-1, 1):
        m.box(point(-0.03, 0.50, k * 0.267), [0.14, 1.25, 0.39], "Oak", "a8643b")
        m.box(point(0.049, 0.706, k * 0.267), [0.14, 0.92, 0.22], "Oak", "9b532c")
        m.box(point(0.035, 0.823, k * 0.267), [0.14, 0.59, 0.119], "Oak", "c4874e")
        beam(point(-0.44, 0.642, k * 0.27), point(-0.91, 0.75, k * 0.34), 0.087, 0.081, "683b26")
        m.rod(point(-0.91, 0.75, k * 0.34), point(-0.735, 0.72, k * 0.34), 0.062, "Hemp", "bd9856", 9)
        for j in (-0.39, 0.38):
            m.box(point(j, 0.571, k * 0.346), [0.031, 0.083, 0.427], "Bronze", IRON)
            for t in (0.462, 0.687):
                m.rod(point(j, t, k * 0.35), point(j, t, k * 0.384), 0.021, "Bronze", GILT, 7)
        m.rod(point(0, 0.89, k * 0.22), point(0, 0.89, k * 0.38), 0.119, "Bronze", "403936", 14)
        m.rod(point(0, 0.89, k * 0.32), point(0, 0.89, k * 0.4), 0.082, "Bronze", BRASS, 14)
    for j in (-0.425, 0.425):
        m.rod(point(j, 0.218, -0.44), point(j, 0.218, 0.44), 0.065, "Bronze", IRON, 10)
    for i in range(4):
        m.group = f"Truck{g}{'ABCD'[i]}"
        k = 1 if i % 2 else -1
        cy = (-0.425 if i < 2 else 0.425) * s

        def ax(d):
            return point(cy, 0.218, (0.36 + d) * k)

        for a, b, r, metal, color in [
            (-0.061, 0.061, 0.209, False, "9e5a2c"),
            (-0.044, 0.044, 0.216, True, IRON),
            (0.054, 0.088, 0.084, True, "312b26"),
            (0.085, 0.093, 0.053, True, BRASS),
        ]:
            m.rod(ax(a), ax(b), r, "Bronze" if metal else "Oak", color, 18)
        m.rod(
            point(cy + 0.118, 0.294, 0.41 * k),
            point(cy + 0.118, 0.294, 0.434 * k),
            0.019,
            "Bronze",
            "292525",
            6,
        )
    m.group = f"Gun{g}"
    profile = [
        (-0.73, 0.037),
        (-0.69, 0.072),
        (-0.65, 0.074),
        (-0.59, 0.04),
        (-0.555, 0.144),
        (-0.49, 0.202),
        (-0.38, 0.218),
        (-0.24, 0.223),
        (0.39, 0.183),
        (0.99, 0.139),
        (1.23, 0.14),
        (1.33, 0.162),
        (1.401, 0.177),
        (1.413, 0.164),
    ]
    m.tube([point(t, 0.89) for t, r in profile], [r for t, r in profile], "Bronze", "353c40", 24)
    for t, r, w in [
        (-0.54, 0.186, 0.036),
        (-0.412, 0.231, 0.077),
        (-0.297, 0.226, 0.02),
        (-0.14, 0.23, 0.044),
        (0.188, 0.209, 0.053),
        (0.74, 0.169, 0.036),
        (1.266, 0.16, 0.023),
        (1.389, 0.179, 0.041),
    ]:
        m.rod(point(t - w / 2, 0.89), point(t + w / 2, 0.89), r, "Bronze", BRASS if t < 1 else "776544", 24)
    m.tube([point(t, 0.89) for t in (1.413, 1.415, 1.22)], [0.164, 0.109, 0.098], "Bronze", "605d51", 24)
    m.rod(point(1.203, 0.89), point(1.23, 0.89), 0.112, "Cord", "0c0d0d", 20)
    m.box(point(-0.25, 1.118), [0.043, 0.055, 0.057], "Bronze", BRASS)


def tackle():
    m.group = "Fittings"
    x = -4.03
    z = deck(x)
    m.box([x + 0.18, 0, z + 0.45], [0.32, 0.33, 0.93], "Oak", "824522")
    for h in (0.08, 0.91):
        m.box([x + 0.18, 0, z + h], [0.47, 0.46, 0.076], "Bronze", BRASS)
    m.rod([x, 0, z + 1.02], [x + 0.34, 0, z + 1.02], 0.096, "Bronze", IRON)
    m.group = "Wheel"

    def rim(t, r, dx=0):
        return [x + dx, r * sin(t), z + 1.02 + r * cos(t)]

    for r, width, c, d in [
        (0.47, 0.065, "985735", 0),
        (0.485, 0.019, GILT, -0.052),
        (0.436, 0.016, BRASS, -0.051),
    ]:
        m.tube([rim(t, r, d) for t in np.linspace(0, TAU, 48)], width, "Bronze" if d else "Oak", c, 9)
    for i in range(10):
        t = i * TAU / 10
        m.tube(
            [rim(t, r) for r in (0.042, 0.17, 0.305, 0.43, 0.54, 0.575, 0.67, 0.697)],
            [0.045, 0.037, 0.022, 0.044, 0.037, 0.047, 0.052, 0.023],
            "Oak",
            "ac6440",
            9,
            True,
        )
        m.rod(rim(t, 0.537), rim(t, 0.574), 0.051, "Bronze", BRASS, 9)
        m.rod(rim(t, 0.464, -0.039), rim(t, 0.464, -0.079), 0.027, "Bronze", GILT, 8)
    m.rod([x - 0.09, 0, z + 1.02], [x + 0.09, 0, z + 1.02], 0.128, "Bronze", BRASS, 16)
    m.rod([x - 0.098, 0, z + 1.02], [x - 0.09, 0, z + 1.02], 0.084, "Paint", INK, 16)
    m.group = "Drum"
    x = -1.08
    y = 1.05
    z = deck(x)
    for a, b, r, c, mat in [
        (0, 0.12, 0.302, DARK, "Oak"),
        (0.12, 0.86, 0.185, OAK, "Oak"),
        (0.36, 0.72, 0.19, DARK, "Oak"),
        (0.77, 0.86, 0.292, RAIL, "Oak"),
        (0.86, 0.905, 0.288, BRASS, "Bronze"),
        (0.905, 0.95, 0.13, IRON, "Bronze"),
    ]:
        m.rod([x, y, z + a], [x, y, z + b], r, mat, c, 16)
    for h in np.arange(0.34, 0.7, 0.051):
        ring(x, y, z + h, 0.206, 0.029, ROPE, "Hemp")
    for i in range(4):
        t = i * TAU / 4
        end = [x + 0.392 * cos(t), y + 0.392 * sin(t), z + 0.816]
        beam([x, y, z + 0.816], end, 0.066, 0.066, DARK)
        m.rod(end, np.array(end) + [0, 0, 0.18], 0.042, "Bronze", BRASS, 9)
    m.group = "Fittings"
    x = 8.65
    z = deck(x)
    for s in (-1, 1):
        m.box([x, s * 0.67, z + 0.31], [0.24, 0.154, 0.62], "Oak", "834722")
        m.box([x, s * 0.67, z + 0.59], [0.242, 0.162, 0.14], "Bronze", IRON)
    m.group = "Windlass"
    m.rod([x, -0.83, z + 0.49], [x, 0.83, z + 0.49], 0.164, "Oak", "76371f", 10)
    for t in np.arange(-0.32, 0.35, 0.062):
        m.tube(
            [[x + 0.181 * sin(a), t, z + 0.49 + 0.181 * cos(a)] for a in np.linspace(0, TAU, 18)],
            0.035,
            "Hemp",
            ROPE,
            7,
        )
    for s in (-1, 1):
        for t in np.arange(0, TAU, TAU / 6):
            m.rod(
                [x, 0.45 * s, z + 0.49],
                [x + 0.35 * sin(t), 0.45 * s, z + 0.49 + 0.35 * cos(t)],
                0.04,
                "Bronze",
                BRASS,
                8,
            )
    y = -breadth(x) - 0.27
    m.group = "Fittings"
    rope([x, -0.29, z + 0.69], [x, y, 3.69], 0.047, 0.031)
    m.group = "Hawser"
    rope([x, y, 3.69], [x, y, 2.5], 0.048)
    m.group = "Anchor"
    m.tube(
        [[x + 0.127 * cos(t), y, 2.41 + 0.127 * sin(t)] for t in np.linspace(0, TAU, 24)],
        0.038,
        "Bronze",
        IRON,
        8,
    )
    beam([x, y, 2.3], [x, y, 1.03], 0.114, 0.132, IRON, "Bronze")
    beam([x - 0.59, y, 2.12], [x + 0.59, y, 2.12], 0.114, 0.151, DARK)
    for k in (-1, 1):
        m.tube(
            [[x, y, 1.047], [x + 0.39 * k, y, 1.13], [x + 0.58 * k, y, 1.31], [x + 0.655 * k, y, 1.56]],
            [0.08, 0.055, 0.125, 0.013],
            "Bronze",
            IRON,
            8,
            True,
        )
    if raider:
        return
    m.group = "Bullseye"
    m.box([-0.082, 0, -0.586], [0.075, 0.09, 1.08], "Oak", "ac733e")
    m.rod([-0.107, 0, 0], [-0.022, 0, 0], 0.443, "Oak", "8d5026", 36)
    for i, (r, c) in enumerate(
        [
            (0.409, "ffdca4"),
            (0.329, "aa3826"),
            (0.246, "f9ecbe"),
            (0.168, "1f4858"),
            (0.091, "ffdca4"),
            (0.038, "bd3523"),
        ]
    ):
        m.rod([-0.027, 0, 0], [-0.016 + i * 0.005, 0, 0], r, "Paint", c, 36)
    for i in range(10):
        m.group = f"Mend{i}"
        patch_board(m)


def cabins():
    m.group = "Fittings"
    for x, h, s in [(-5.6, 1.78, -1), (7.62, 0.79, 1)]:
        z = sheer(x)
        r = breadth(x)
        for i, w in enumerate(np.linspace(-r, r, 18)[:-1]):
            m.box(
                [x + s * 0.064, w + r / 17, z + h / 2],
                [0.128, r * 2 / 17 - 0.006, h],
                "Oak",
                ["8a512c", "9b5b33", "724628"][i % 3],
            )
        for t in (-1, 1):
            m.box([x, 0.95 * t, z + h / 2], [0.165, 0.097, h], "Paint", DARK)
        m.box([x, 0, z + h - 0.054], [0.153, 2 * r, 0.109], "Oak", RAIL)
        for y in [2, -2] if s < 0 else [0]:
            start = -3.7 if s < 0 else 6.77
            n = 9 if s < 0 else 4
            step = abs(start - x) / n
            for i in range(n):
                cx = start + s * (i + 0.5) * step
                m.box(
                    [cx, y, sheer(cx) + h * (i + 0.5) / n - 0.06],
                    [step + 0.005, 0.997, 0.135],
                    "Oak",
                    "bd8145",
                )
                m.box(
                    [cx + s * step * 0.391, y, sheer(cx) + h * (i + 0.5) / n - 0.136],
                    [0.063, 0.993, 0.209],
                    "Oak",
                    "83502a",
                )
            for k in (-1, 1):
                beam([start, y + k * 0.52, sheer(start)], [x, y + k * 0.52, z + h], 0.088, 0.205, DARK)
    x = -5.6
    z = sheer(x)
    for y in (-0.389, 0.389):
        m.box([x + 0.011, y, z + 0.85], [0.066, 0.755, 1.63], "Paint", "3d4d51")
        for t in (0.23, 1.44):
            m.box([x + 0.046, y, z + t], [0.057, 0.737, 0.085], "Oak", "875436")
        m.rod([x + 0.04, 0.19 * y, z + 0.80], [x + 0.111, 0.19 * y, z + 0.80], 0.056, "Bronze", BRASS)
    for y in [-1.39, 1.39]:
        beam([x, y, z + 1.18], [x + 0.44, y, z + 1.18], 0.111, 0.11, DARK)
    for x, w, h in [(1.27, 1.8, 0.163), (-7.02, 1.06, 0.06)]:
        z = deck(x)
        m.box([x, 0, z + 0.019], [w, w, 0.065], "Cord", "291914")
        for i in range(12):
            a = w * (i / 11 - 0.5)
            u = 0.139 if i in (0, 11) else 0.051
            m.box([x + a, 0, z + h / 2], [u, w + 0.08, h], "Oak", "965c33")
            m.box([x, a, z + h / 2], [w + 0.09, u, h + 0.002], "Oak", "a36c43")
    for x, y, r in [
        (3.16, -2.28, 0.77),
        (3.53, -1.921, 0.71),
        (7, 1.46, 0.77),
        (-9.1, -1.65, 0.92),
        (-9.1, 1.65, 0.88),
    ]:
        barrel(x, y, r)
    x = -10
    z = deck(x)
    r = breadth(x)
    for i in range(24):
        y = r * (2 * (i + 0.5) / 24 - 1)
        m.box([x, y, z - 1.087], [0.12, r / 12 - 0.004, 2.17], "Paint", BLUE if not raider else RED)
    for y in np.linspace(-1.87, 1.87, 7):
        m.box([x - 0.083, y, z - 0.8], [0.123, 0.588, 0.92], "Oak", DARK)
        m.box([x - 0.15, y, z - 0.8], [0.026, 0.486, 0.827], "Glass", "fab965")
        for k in (-1, 1):
            m.box([x - 0.177, y + k * 0.078, z - 0.8], [0.029, 0.035, 0.847], "Bronze", BRASS)
            m.box([x - 0.177, y, z - 0.8 + k * 0.135], [0.031, 0.474, 0.036], "Oak", DARK)
        m.box([x, y, z + 0.407], [0.1, 0.108, 0.82], "Oak", DARK)
    for t in (-1.94, -1.28, -0.28, 0, 0.87):
        m.box([x - 0.09, 0, z + t], [0.23, 2 * r, 0.129], "Oak", RAIL)
    for y in (-2.09, 0, 2.09):
        place = -10.19
        m.rod([place, y, z + 0.07], [place, y, z + 1.25], 0.059, "Bronze", IRON)
        m.rod([place, y, z + 1.12], [place, y, z + 1.54], [0.169, 0.217], "Glass", "ffe8a9", 8)
        for t, h in [(1.11, 0.202), (1.552, 0.245)]:
            m.rod([place, y, z + t], [place, y, z + t + 0.05], h, "Bronze", DARK, 8)
        m.rod([place, y, z + 1.588], [place, y, z + 1.79], [0.249, 0.04], "Bronze", BRASS, 8)
        for i in range(8):
            a = i * TAU / 8
            m.rod(
                [place + 0.17 * cos(a), y + 0.17 * sin(a), z + 1.136],
                [place + 0.216 * cos(a), y + 0.216 * sin(a), z + 1.56],
                0.019,
                "Bronze",
                IRON,
                5,
            )


def mast(i, x, height, crow, radius):
    m.group = f"Mast{i}"
    z = deck(x)
    m.tube(
        [[x, 0, t] for t in (z - 0.1, z + 1.8, crow - 0.83, crow, crow + 0.2, height)],
        np.array([1.08, 1.0, 0.69, 0.685, 0.57, 0.25]) * radius,
        "Oak",
        "926139",
        20,
        True,
    )
    for t in (z + 0.11, z + 0.605, z + 1.32, z + 4.01, crow - 1.11, crow + 0.82, height - 0.82):
        r = radius * (
            1.07
            if t < z + 2
            else 0.97
            if t < crow - 2
            else 0.745
            if t < crow
            else 0.614
            if t < height - 1
            else 0.308
        )
        m.rod([x, 0, t], [x, 0, t + 0.105], r, "Bronze", IRON, 18)
        ring(x, 0, t + 0.113, r, 0.017, BRASS)
    m.rod([x, 0, z + 0.01], [x, 0, z + 0.23], [radius * 1.36, radius * 1.27], "Oak", DARK, 16)
    for j in range(6):
        ring(x, 0, z + 0.295 + j * 0.056, radius * 1.125, 0.031, ROPE, "Hemp")
    if i != 2:
        r = radius * 3.28
        m.rod([x, 0, crow - 0.27], [x, 0, crow], [0.42, r], "Oak", DARK, 18)
        m.rod([x, 0, crow], [x, 0, crow + 0.384], [r, r + 0.064], "Paint", "70402d", 18)
        for h in (0, 0.37, 0.738):
            ring(x, 0, crow + h, r + 0.068, 0.048, RAIL, "Oak")
        for j in range(14):
            t = j * TAU / 14
            m.rod(
                [x + (r + 0.064) * cos(t), (r + 0.064) * sin(t), crow],
                [x + (r + 0.064) * cos(t), (r + 0.064) * sin(t), crow + 0.75],
                0.037,
                "Oak",
                DARK,
                6,
            )
    for k in (-1, 1):
        xa, xb = [(-1.36, -0.23), (3.11, 4.02), (-9.12, -7.7)][i]
        a, b = (
            np.array([xa, k * (breadth(xa) + 0.22), deck(xa) + 0.86]),
            np.array([xb, k * (breadth(xb) + 0.22), deck(xb) + 0.86]),
        )
        target = np.array([x, 0.26 * k, crow - 0.22])
        beam(a - [0, 0, 0.087], b - [0, 0, 0.087], 0.32, 0.153, DARK)
        for j in np.linspace(0, 1, 5):
            p = a * (1 - j) + b * j
            end = target + (p - a) * 0.19
            rope([p[0], p[1] - 0.17 * k, sheer(p[0]) - 0.275], p, 0.032)
            rope(p, end, 0.031, 0.0, "826446")
            for h in (0.06, 0.32):
                mid = p + (end - p) * h / (end[2] - p[2])
                m.rod(mid - [0, 0.046, 0], mid + [0, 0.046, 0], 0.087, "Oak", DARK, 9)
            if i != 2:
                rope(end, [x + 0.14 * j, k * 0.086, height - 0.16], 0.019)
        for j in np.arange(0.062, 0.948, 0.039):
            rope(a * (1 - j) + target * j, b * (1 - j) + (target + (b - a) * 0.19) * j, 0.012)
    # streamers have a curled trailing edge
    u, v = np.meshgrid(np.linspace(0, 1, 25), np.linspace(0, 1, 5))
    f = np.stack(
        [
            x - u * (3.08 if i == 0 else 1.89),
            -0.5 * u + (0.062 + 0.087 * u) * np.sin(u * 12 + v * 0.7),
            height - v * (1.01 - 0.61 * u) + 0.23 * u + 0.17 * np.sin(10 * u) * u,
        ],
        -1,
    )
    m.grid(f, "Canvas", "29282c" if raider else ["ca3921", "206476", "d54c29"][i], f[:, :, [0, 2]])
    m.grid(f[-2:] + [0, 0.008, 0], "Canvas", "c3602d" if raider else "f8cf76")


def square_sail(idx, x, z, h, width):
    m.group = "Standing"
    m.tube(
        [[x, y, z] for y in (-width - 0.57, 0, width + 0.57)],
        [0.068, 0.163, 0.068],
        "Oak",
        "633720",
        12,
        True,
    )
    for k in (-1, 1):
        rope([x, k * (width + 0.52), z], [x - 0.32, 0.13 * k, z + (1.67 if idx % 2 else 3.65)], 0.026, 0.16)
        line_x = -5.41 if idx < 2 else 0.17
        rope([x, k * (width + 0.42), z], [line_x, k * breadth(line_x), deck(line_x) + 0.892], 0.026, 0.37)
        for y in (0.23, width - 0.15, width + 0.421):
            m.rod([x, k * y, z], [x, k * (y + 0.11), z], 0.174 if y < 1 else 0.097, "Bronze", BRASS, 10)
    m.group = f"Sail{idx}"

    def surface(u, v, dx=0.0):
        y = u * width * (1 - 0.062 * v + 0.034 * np.sin(pi * v))
        stretch = 1 - 0.103 * (1 - u * u) * v
        depth = 0.118 + h * (0.184 + 0.042 * (1 - u * u)) * np.sin((v * 0.855 + 0.016) * pi)
        wrinkle = 0.031 * np.cos(u * width * 10.9 + 2.1 * v) + 0.026 * np.cos(u * width * 5.26 - v * 3)
        return np.stack([x + depth + wrinkle + dx, y, z - h * v * stretch], -1)

    pale = "56483d" if raider else "f9e7bf"
    count = int(width * 2 / 0.648)
    for j in range(count):
        a, b = -1 + 2 * j / count, -1 + 2 * (j + 1) / count
        u, v = np.meshgrid(np.linspace(a, b, 5), np.linspace(0, 1, 20))
        q = surface(u, v)
        tone = rgb(pale) * rng.uniform(0.86, 1.07)
        pressure = (0.93 - 0.21 * np.maximum(0, np.cos(3.8 * v)) ** 8) * (1 - 0.14 * u * u)
        m.grid(
            q, "Canvas", tone * pressure[..., None], np.stack([u * width / 1.3, v * h / 1.3], -1), flip=True
        )
        m.tube(q[:, 0], 0.012, "Cord", "352926" if raider else "af956d", 4)
    for k in (-1, 1):
        v = np.linspace(0, 1, 18)
        q = surface(k + v * 0, v)
        m.tube(q, 0.022, "Hemp", ROPE, 6)
        rope(q[-1], [x - 0.33, k * (width + 0.295), z], 0.019, 0.36)
    for dx in (-0.026, 0.026):
        for t, col, b in [(0.91, "a94022" if raider else BLUE, 0.039), (0.965, BRASS, 0.014)]:
            u, v = np.meshgrid(np.linspace(-1, 1, 77), np.array([t, t + b]))
            m.grid(surface(u, v, dx), "Canvas", col)
        if idx not in (0, 3):
            continue

        def symbol(points, tint):
            # Local ink on both faces of the same curved fabric.
            r = 0.326
            u, v = points
            p = surface(u * r * h / width, 0.472 + v * r, dx * 1.8)
            m.grid(p, "Canvas", tint)

        def disk(a, b, r, c):
            t, d = np.meshgrid(np.linspace(0, TAU, 29), np.linspace(0.001, r, 9))
            symbol((a + np.cos(t) * d, b + np.sin(t) * d), c)

        if raider:
            bone = "ead4aa"
            for k in (-1, 1):
                u, v = np.meshgrid(np.linspace(-0.79, 0.79, 32), [-0.041, 0.041])
                symbol((u, v + k * u * 0.69 + 0.259), bone)
            disk(0, -0.19, 0.626, bone)
            for k in (-1, 1):
                disk(k * 0.256, -0.20, 0.154, "231f1c")
            disk(0, 0.056, 0.079, "231f1c")
        else:
            t, d = np.meshgrid(np.linspace(0, TAU, 64), [0.523, 0.606])
            symbol((np.cos(t) * d, np.sin(t) * d), "b4843f")
            for i in range(8):
                u, v = np.meshgrid(np.linspace(0, 0.717 if i % 2 else 0.916, 20), [-0.14, 0.002, 0.14])
                a = i * TAU / 8
                v = v * (1 - u / u.max())
                symbol((u * cos(a) - v * sin(a), u * sin(a) + v * cos(a)), BLUE if i % 2 == 0 else "d5a14c")
            disk(0, 0, 0.189, "d6a456")
            disk(0, 0, 0.088, RED)


def rigging():
    for i, values in enumerate(
        [(-1.08, 23.68, 14.66, 0.342), (5.56, 18.69, 12.21, 0.266), (-7.75, 15.88, 12, 0.231)]
    ):
        mast(i, *values)
    m.group = "Standing"
    boom = [16.54, 0, 5.77]
    m.rod([9.04, 0, 3.71], boom, [0.195, 0.091], "Oak", "744124", 14)
    for i in np.linspace(0.36, 0.985, 7):
        p = np.array(boom) - np.array([7.5, 0, 2.06]) * i
        m.rod(p, p + [0.14, 0, 0.039], 0.21 - 0.096 * (1 - i), "Hemp", ROPE, 9)
    for a, b in [
        ([-11, 0, 4.82], [-7.75, 0, 15.48]),
        ([-7.75, 0, 15.43], [-1.08, 0, 23.08]),
        ([-7.75, 0, 12], [-1.08, 0, 20.03]),
        ([-1.08, 0, 22.99], [5.56, 0, 18.29]),
        ([-1.08, 0, 19.55], [5.56, 0, 12.53]),
        ([-1.08, 0, 14.22], [5.56, 0, 8.64]),
        ([5.56, 0, 18.31], boom),
        ([5.56, 0, 15.95], [14.3, 0, 5.18]),
        ([5.56, 0, 12.12], [12.49, 0, 4.57]),
        (boom, [10.93, 0, 1.75]),
    ]:
        rope(a, b, 0.032, 0.22)
    for k in (-1, 1):
        for x, z, a in [
            (-7.75, 15.5, -10),
            (-1.08, 22.63, -9.53),
            (-1.08, 15.1, -6.15),
            (5.56, 17.8, -0.02),
            (5.56, 12.35, 9.11),
        ]:
            rope([x, 0.07 * k, z], [a, breadth(a) * k, deck(a) + 0.87], 0.027, 0.28)
        rope(boom, [9, breadth(9) * k, deck(9) + 0.9], 0.027, 0.26)
    for i, data in enumerate(
        [
            (-0.68, 13.82, 7.17, 7.21),
            (-0.81, 20.96, 5.92, 5.06),
            (5.91, 11.31, 5.77, 5.88),
            (5.83, 16.32, 3.77, 3.91),
        ]
    ):
        square_sail(i, *data)
    m.group = "Standing"
    a, b, c = np.array([-12.93, 0.17, 16.46]), np.array([-6.46, 0.26, 7.11]), np.array([-12.06, 0.42, 7.437])
    m.rod(a, b, [0.066, 0.137], "Oak", "6b4329", 11)
    rope(a, [-7.75, 0, 15.52], 0.029, 0.15)
    m.group = "Sail4"
    u, v = np.meshgrid(np.linspace(0, 1, 26), np.linspace(0, 1, 28))
    q = a + (v[..., None] * ((b - a) + (c - b) * u[..., None]))
    q[:, :, 1] += 0.71 * v * np.sin(u * pi) + 0.33 * np.sin(v * pi)
    m.grid(q, "Canvas", "4a3532" if raider else "ead6ad", q[:, :, [0, 2]] * 0.57)
    m.tube(q[:, -1], 0.033, "Hemp", ROPE, 6)
    m.tube(q[-1], 0.055, "Canvas", RED if raider else BLUE, 8)


if __name__ == "__main__":
    for raider in (False, True):
        rng = np.random.default_rng(1497)
        m = Model("Corsair" if raider else "Windward")
        hull()
        cabins()
        tackle()
        for i in range(6):
            cannon(i)
        rigging()
        m.save()
