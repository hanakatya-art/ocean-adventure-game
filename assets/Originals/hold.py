"""The lower deck of Windward. Dimensions are in the ship frame used by Hold.cpp."""

from itertools import pairwise

import numpy as np
from geometry import TAU, Model, patch_board, rgb

m = Model("Hold")
floor = -0.72
brass = "f1b864"
iron = "574b40"
walnut = "956241"
green = "39706a"
rng = np.random.default_rng(7284)


def half(x):
    return 3.29 * (1 - 0.29 * (max(-x, 0) / 10) ** 2.4 - 0.991 * (max(x, 0) / 11.2) ** 2.65)


def sidewall(x, z):
    return half(x) * np.interp(z, [floor, 0.03, 0.9, 1.98], [0.815, 0.906, 0.934, 0.92])


def ring(center, radius, thickness, mat="Bronze", tint=brass, plane="xy", count=30):
    theta = np.linspace(0, TAU, count + 1)
    p = np.tile(np.array(center, float), (count + 1, 1))
    p[:, "xyz".index(plane[0])] += radius * np.cos(theta)
    p[:, "xyz".index(plane[1])] += radius * np.sin(theta)
    m.tube(p, thickness, mat, tint, 7)


def floorboards():
    m.group = "Hold"
    x0, x1 = -8.68, 8.31
    fx = np.linspace(x0, x1, 92)
    width = np.array([0.83 * half(x) for x in fx])
    m.grid(
        np.stack([np.stack([fx, sign * width, fx * 0 + floor - 0.015], -1) for sign in (-1, 1)]),
        "Cord",
        "241812",
    )
    # Each plank is trimmed to the hull. The outside edge is shaded beneath the knees.
    for sign in (-1, 1):
        for n in range(12):
            left = x0
            y = n * 0.227
            while left < x1:
                right = min(left + rng.uniform(2.55, 4.25), x1)
                x = np.linspace(left, right - 0.005, 14)
                width = np.array([0.809 * half(v) for v in x])
                a, b = np.minimum(width, y), np.minimum(width, y + 0.222)
                keep = b - a > 0.001
                if keep.sum() > 1:
                    X, Y = x[keep], np.array([a[keep], b[keep]]) * sign
                    base = np.broadcast_to(X, Y.shape)
                    p = np.stack([base, Y, base * 0 + floor], -1)
                    uv = np.stack([(base - left) / 2.45 + rng.random(), Y * 1.85], -1)
                    shadow = np.clip((width[keep] - np.abs(Y)) / 0.75, 0.26, 1.0)
                    tint = rgb("ce9c68") * rng.uniform(0.64, 1.04) * shadow[..., None]
                    m.grid(p, "Oak", tint, uv, flip=sign < 0)
                    if abs(y + 0.1) < min(width) - 0.03:
                        for pos in [left + 0.055, right - 0.063]:
                            m.rod(
                                [pos, sign * (y + 0.11), floor - 0.01],
                                [pos, sign * (y + 0.11), floor + 0.004],
                                0.013,
                                "Bronze",
                                iron,
                                6,
                            )
                left = right
    for i in range(15):
        left = x0 + i * (x1 - x0) / 15
        right = x0 + (i + 1) * (x1 - x0) / 15
        w = half((left + right) / 2) * 0.906

        def ceiling(a, b, y, width):
            m.box([(b + a) / 2, y, 1.989], [b - a, width, 0.074], "Oak", "996d4d")

        if left < 2.03 and right > 0.51:
            if left < 0.51:
                ceiling(left, 0.51, 0, w * 2)
            if right > 2.03:
                ceiling(2.03, right, 0, w * 2)
            for s in (-1, 1):
                ceiling(max(left, 0.51), min(2.03, right), s * (w + 0.815) * 0.5, w - 0.815)
        else:
            ceiling(left, right, 0, w * 2)
    for s in (-1, 1):
        m.box([1.27, s * 0.86, 1.923], [1.72, 0.10, 0.22], "Oak", walnut)
        m.box([1.27 + s * 0.81, 0, 1.923], [0.10, 1.67, 0.22], "Oak", walnut)
    # Wrought metal hand rails and hardwood steps through the open hatch.
    for s in (-1, 1):
        m.beam([1.73, s * 0.405, floor], [1.92, s * 0.405, 2.05], 0.095, 0.114, "Oak", "c68848")
        m.rod([1.70, s * 0.405, 0.24], [1.82, s * 0.405, 1.915], 0.024, "Bronze", brass, 12)
    for z in np.linspace(floor + 0.21, 1.86, 9):
        x = 1.69 + 0.07 * (z - floor)
        m.box([x, 0, z], [0.20, 0.806, 0.068], "Oak", "d39655")
        for s in (-1, 1):
            m.rod([x - 0.115, s * 0.32, z], [x + 0.086, s * 0.32, z], 0.02, "Bronze", brass)
    for x in (-1.08, 5.56):
        m.rod([x, 0, floor], [x, 0, 2.035], 0.25 if x < 0 else 0.215, "Oak", walnut, 18)
        for z in (floor + 0.055, floor + 0.355, 1.57, 1.77):
            m.rod(
                [x, 0, z],
                [x, 0, z + 0.061],
                0.265 if x < 0 else 0.23,
                "Bronze",
                iron if z != 1.57 else brass,
                18,
            )
        for z in (0.04, 0.087, 0.134):
            ring([x, 0, z], 0.256 if x < 0 else 0.22, 0.026, "Hemp", "b4844b")


def ribs():
    m.group = "Hold"
    x = np.linspace(-8.67, 8.33, 58)
    for sign in (-1, 1):
        h = np.linspace(floor - 0.10, 2.0, 18)
        Z, X = np.meshgrid(h, x, indexing="ij")
        bg = [[sign * (sidewall(v, level) + 0.017) for v in x] for level in h]
        m.grid(np.stack([X, bg, Z], -1), "Cord", "29180e", flip=sign < 0)
        for i in range(13):
            z = floor - 0.058 + i * 0.215
            Z, X = np.meshgrid([z, z + 0.212], x, indexing="ij")
            ys = np.array([[sign * sidewall(v, h) for v in x] for h in (z, z + 0.212)])
            uv = np.stack([X / 2.7 + rng.random(), Z * 1.7], -1)
            tint = rgb("ad754b" if i not in (2, 9) else "406768") * rng.uniform(0.77, 1.06)
            m.grid(np.stack([X, ys, Z], -1), "Oak", tint, uv, flip=sign < 0)
        for z in (floor + 0.031, 0.968, 1.82):
            path = [[xi, sign * (sidewall(xi, z) - 0.016), z] for xi in x]
            m.tube(path, 0.051, "Oak", "523423", 7)
        for x0 in (-8.45, -6.22, -4.66, -2.42, -0.19, 2.35, 3.92, 5.94, 8.04):
            coords = [(x0, sign * (sidewall(x0, h) - 0.048), h) for h in (floor, -0.10, 0.86, 1.4, 1.96)]
            for a, b in pairwise(coords):
                m.beam(a, b, 0.169, 0.193, "Oak", "815132")
            y = sidewall(x0, 1.4) - 0.27
            m.beam([x0, sign * (y + 0.16), 1.08], [x0, sign * (y - 0.32), 1.86], 0.14, 0.15, "Oak", "a97140")
            for z in (0.81, 1.21):
                yz = sign * (sidewall(x0, z) - 0.12)
                m.rod([x0, yz, z], [x0, yz - sign * 0.064, z], 0.035, "Bronze", "967458", 8)
            if sign > 0:
                m.box([x0, 0, 1.862], [0.198, 2 * (y + 0.24), 0.182], "Oak", "84512b")
                for k in (-1, 1):
                    m.box([x0, k * max(0.4, y - 0.44), 1.842], [0.214, 0.097, 0.171], "Bronze", "534032")
    for x0, side in [(-8.57, 1), (8.19, -1)]:
        w = half(x0) * 0.89
        for i in range(11):
            m.box([x0, 0, floor + 0.124 + i * 0.247], [0.11, 2 * w, 0.244], "Oak", "946143")
        for off in (-1, 1):
            y = off * (w - 0.27)
            m.box([x0 + side * 0.085, y, 0.61], [0.126, 0.14, 2.64], "Oak", walnut)
            m.beam(
                [x0 + side * 0.097, y, floor],
                [x0 + side * 0.097, y * 0.28, 0.93],
                0.09,
                0.106,
                "Oak",
                "714a36",
            )


def windows():
    m.group = "Hold"
    for s in (-1, 1):
        for x in (-7.19, -3.54, 1.14, 4.94, 7.12):
            z = 1.24
            y = s * (sidewall(x, z) - 0.095)
            m.rod([x, y - 0.12 * s, z], [x, y + 0.065 * s, z], 0.312, "Oak", "623f2a", 28)
            for r, thick, tint in [(0.279, 0.035, brass), (0.213, 0.016, "916344")]:
                ring([x, y - 0.146 * s, z], r, thick, "Bronze", tint, "xz")
            m.group = "Seaglass"
            m.rod([x, y - 0.148 * s, z], [x, y - 0.115 * s, z], 0.214, "Glass", "98e8e9", 32)
            m.group = "Hold"
            for a in np.linspace(0, TAU, 8, endpoint=False):
                px = x + 0.274 * np.cos(a)
                pz = z + 0.274 * np.sin(a)
                m.rod([px, y - 0.17 * s, pz], [px, y - 0.19 * s, pz], 0.018, "Bronze", iron, 6)
            for off in (-0.102, 0.102):
                m.rod(
                    [x + off, y - 0.17 * s, z - 0.18],
                    [x + off, y - 0.17 * s, z + 0.18],
                    0.011,
                    "Bronze",
                    "734731",
                )
    # Gilded compass inlay in the aft bulkhead.
    x = -8.39
    m.rod([x - 0.06, 0, 1.01], [x, 0, 1.01], 0.676, "Paint", "204c55", 48)
    for r in (0.48, 0.62, 0.67):
        ring([x + 0.01, 0, 1.01], r, 0.014, "Bronze", brass, "yz", 52)
    for i in range(16):
        a = i * TAU / 16
        axis = np.array([0, np.cos(a), np.sin(a)])
        side = np.array([0, -np.sin(a), np.cos(a)])
        origin = np.array([x + 0.022, 0, 1.01])
        long = 0.58 if i % 4 == 0 else 0.412 if i % 2 == 0 else 0.27
        m.add(
            [
                origin,
                origin + axis * 0.16 - side * 0.055,
                origin + axis * long,
                origin + axis * 0.16 + side * 0.055,
            ],
            [[0, 1, 2], [0, 2, 3]],
            "Bronze",
            brass,
        )
    m.rod([x, 0, 1.01], [x + 0.06, 0, 1.01], 0.124, "Bronze", brass, 20)


def lantern(x, y, z):
    m.group = "Hold"
    # Chain, oil cup, flared cap and hinged wire cage.
    m.rod([x, y, z + 0.19], [x, y, 1.933], 0.013, "Bronze", iron)
    ring([x, y, z + 0.241], 0.051, 0.011, "Bronze", "d19953", "yz", 12)
    for sign in (-1, 1):
        m.rod([x, y, z + 0.137 * sign], [x, y, z + 0.18 * sign], [0.126, 0.091], "Bronze", "bb8145", 12)
        ring([x, y, z + 0.14 * sign], 0.122, 0.012)
    m.rod([x, y, z + 0.179], [x, y, z + 0.223], 0.058, "Bronze", iron)
    for a in np.linspace(0, TAU, 6, endpoint=False):
        X, Y = x + 0.108 * np.cos(a), y + 0.108 * np.sin(a)
        m.rod([X, Y, z - 0.151], [X, Y, z + 0.151], 0.009, "Bronze", iron, 6)
    m.group = "OilFlame"
    m.rod([x, y, z - 0.138], [x, y, z + 0.138], 0.096, "Glass", "ffe295", 12)


def cask(x, y, z, r=0.387, h=1.00):
    m.group = "Stores"
    # Tapered staves, individual hoops and a recessed wooden head.
    m.rod([x, y, z], [x, y, z + h], r * 0.81, "Oak", "39251b", 16)
    hs = np.array([0, 0.12, 0.48, 0.84, 1.0]) * h + z
    for a in np.linspace(0, TAU, 16, endpoint=False):
        th = np.array([a, a + TAU / 16 - 0.008])
        radii = r * np.array([0.83, 0.91, 1.0, 0.91, 0.83])[:, None]
        p = np.stack(
            [x + radii * np.cos(th), y + radii * np.sin(th), np.broadcast_to(hs[:, None], (5, 2))], -1
        )
        u, v = np.meshgrid(th, hs)
        m.grid(p, "Oak", rgb("b97f4f") * rng.uniform(0.56, 1.08), np.stack([v * 0.65, u * 0.8], -1))
    m.rod([x, y, z + h - 0.103], [x, y, z + h - 0.022], r * 0.84, "Oak", "bd8d52", 16)
    for f1, f2 in [(0, 0.85), (0.152, 0.945), (0.74, 0.962), (0.928, 0.88)]:
        m.rod([x, y, z + h * f1], [x, y, z + h * (f1 + 0.056)], r * f2, "Bronze", iron, 16)
    for y1 in (-0.11, 0.05):
        m.box([x, y + y1, z + h - 0.012], [r * 1.41, 0.057, 0.026], "Oak", "90582f")
    m.rod(
        [x + 0.079, y + 0.153, z + h - 0.015], [x + 0.079, y + 0.153, z + h + 0.014], 0.037, "Oak", "633d24"
    )


def crate(x, y, z, w=0.76):
    m.group = "Stores"
    for i in range(5):
        m.box([x, y, z + w * 0.2 * (0.5 + i)], [w, w, w * 0.196], "Oak", "bb804e" if i % 2 else "d09358")
    for side in (-1, 1):
        for d in (-1, 1):
            m.box(
                [x + 0.44 * w * side, y + 0.44 * w * d, z + 0.5 * w],
                [0.18 * w, 0.18 * w, w * 1.05],
                "Oak",
                walnut,
            )
        for h in (0.065, 0.935):
            m.box([x, y + w * 0.52 * side, z + h * w], [1.07 * w, 0.066 * w, 0.127 * w], "Oak", "7b4525")
            m.box([x + w * 0.52 * side, y, z + h * w], [0.066 * w, 1.07 * w, 0.127 * w], "Oak", "7b4525")
        m.beam(
            [x - w * 0.4, y + side * w * 0.51, z + w * 0.13],
            [x + w * 0.4, y + side * w * 0.51, z + w * 0.87],
            w * 0.053,
            w * 0.10,
            "Oak",
            "96552b",
        )
        for d in (-1, 1):
            m.rod(
                [x + d * w * 0.46, y + side * w * 0.53, z + w * 0.91],
                [x + d * w * 0.46, y + side * w * 0.57, z + w * 0.91],
                w * 0.023,
                "Bronze",
                iron,
                6,
            )


def coil(x, y, z):
    t = np.linspace(0, TAU * 4.7, 138)
    r = np.linspace(0.073, 0.294, len(t))
    m.tube(
        np.stack([x + r * np.cos(t), y + r * np.sin(t), z + 0.016 + 0.007 * np.cos(t * 3)], -1),
        0.022,
        "Hemp",
        "d7af7c",
        7,
        True,
    )


def stores():
    for i, (x, y) in enumerate(
        [
            (-5.55, 1.78),
            (-5.55, -1.78),
            (3.24, 1.87),
            (3.24, -1.87),
            (-1.26, 1.95),
            (-1.26, -1.95),
            (6.47, 0.0),
        ]
    ):
        if i in (0, 2, 5):
            cask(x, y, floor)
            coil(x, y, floor + 1.034)
        else:
            crate(x, y, floor)
            if i in (1, 4):
                crate(x - 0.065, y - 0.08, floor + 0.79, 0.54)
            else:
                coil(x, y, floor + 0.8)
    # Sea chest with side handles, metal straps and a brass latch.
    x, y, z = -7.97, 0.0, floor + 0.48
    for i in range(5):
        m.box([x, y, floor + 0.10 + 0.181 * i], [0.874, 1.48, 0.177], "Paint", green)
    m.box([x, y, z + 0.478], [0.96, 1.53, 0.14], "Oak", "ba8048")
    for s in (-1, 1):
        m.box([x + 0.446, y + 0.54 * s, z], [0.055, 0.084, 0.992], "Bronze", iron)
        m.box([x, y + 0.54 * s, z + 0.554], [0.97, 0.084, 0.023], "Bronze", iron)
        for level in (-0.33, -0.12, 0.08, 0.29, 0.43):
            m.rod(
                [x + 0.47, y + 0.54 * s, z + level],
                [x + 0.487, y + 0.54 * s, z + level],
                0.019,
                "Bronze",
                brass,
            )
        ring([x, 0.772 * s, z], 0.10, 0.014, "Bronze", brass, "xz", 16)
        m.box([x, y, z + 0.346 * s], [0.9, 1.493, 0.035], "Bronze", brass)
    m.box([x + 0.46, y, z + 0.14], [0.055, 0.174, 0.32], "Bronze", brass)
    m.rod([x + 0.47, y, z + 0.12], [x + 0.50, y, z + 0.12], 0.041, "Bronze", iron)
    # The reward is a fitted insulated case, copper strapping and a silver fish escutcheon.
    m.group = "Icebox"
    m.box([x + 0.03, y, z + 0.505], [0.987, 1.581, 0.193], "Paint", "3898a1")
    for s in (-1, 1):
        m.box([x + 0.035, y + s * 0.667, z + 0.506], [0.993, 0.063, 0.229], "Bronze", "efb76d")
    m.box([x + 0.526, y, z + 0.49], [0.043, 0.487, 0.208], "Bronze", "e9b463")
    m.add(
        [
            [x + 0.551, y + dy, z + 0.49 + dz]
            for dy, dz in [
                (-0.132, 0),
                (-0.031, -0.071),
                (0.103, 0),
                (-0.031, 0.071),
                (0.17, 0.069),
                (0.17, -0.069),
            ]
        ],
        [[0, 1, 2], [0, 2, 3], [2, 5, 4]],
        "Cord",
        "e6fff8",
    )


def pump():
    m.group = "Stores"
    x, y = -3.24, 0.0
    for k in (-1, 1):
        m.box([x, 0.236 * k, floor + 0.082], [0.7, 0.128, 0.153], "Oak", "93592c")
    m.rod([x, y, floor], [x, y, 0.143], 0.197, "Paint", "a13723", 20)
    for z in (floor + 0.086, -0.416, -0.08, 0.072):
        m.rod([x, y, z], [x, y, z + 0.06], 0.217, "Bronze", brass, 20)
    for s in (-1, 1):
        m.box([x, y + s * 0.118, 0.134], [0.148, 0.054, 0.244], "Bronze", iron)
        m.rod([x + 0.04, s * 0.08, 0.18], [x + 0.04, s * 0.202, 0.18], 0.058, "Bronze", brass)
    m.tube(
        [[x, 0.12, -0.14], [x, 0.288, -0.14], [x, 0.33, -0.15], [x, 0.352, -0.201], [x, 0.352, -0.635]],
        0.058,
        "Bronze",
        "cb8b50",
        12,
    )
    m.group = "PumpGrip"
    m.rod([x - 0.23, 0, 0.18], [x + 0.746, 0, 0.18], [0.062, 0.043], "Oak", "bf7540", 12)
    for side in (-1, 1):
        m.rod([-2.475, 0, 0.18], [-2.475, 0.327 * side, 0.18], 0.048, "Bronze", "bc7534", 14)
        m.rod([-2.475, 0.14 * side, 0.18], [-2.475, 0.302 * side, 0.18], 0.054, "Hemp", "905427", 12)


def bilge():
    m.group = "BilgeWater"
    X, V = np.meshgrid(np.linspace(-8.59, 8.19, 93), np.linspace(-1, 1, 33))
    y = np.array([half(v) for v in X[0]])[None, :] * V * 0.894
    m.grid(
        np.stack([X, y, np.zeros_like(X)], -1),
        "Glass",
        "367685",
        norm=np.broadcast_to([0, 0, 1], (*X.shape, 3)),
    )
    for i in range(10):
        m.group = f"Breach{i}"
        # Splintered inner planking. Local +x faces out of the hull.
        m.rod([0.018, 0, 0], [-0.045, 0, 0], 0.202, "Cord", "0f1a1c", 13)
        for k in range(15):
            a = TAU * k / 15
            dy, dz = np.sin(a), np.cos(a)
            size = rng.uniform(0.27, 0.44)
            m.rod(
                [0.041, dy * size, dz * size],
                [-rng.uniform(0.094, 0.215), dy * 0.16, dz * 0.16],
                [0.077, 0.013],
                "Oak",
                "bc8c53" if k % 2 else "7c4b34",
                6,
            )
        m.group = f"Plug{i}"
        patch_board(m)


if __name__ == "__main__":
    floorboards()
    ribs()
    windows()
    for q in [(-6.2, -1.08, 1.45), (-2.44, 1.16, 1.42), (2.36, 1.55, 1.43), (5.93, 1.05, 1.45)]:
        lantern(*q)
    stores()
    pump()
    bilge()
    m.save()
