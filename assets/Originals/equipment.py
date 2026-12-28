"""Independent tools and repair parts for the original 0.5 crew and ship."""

from math import pi

import numpy as np
from geometry import TAU, Model, patch_board, rgb

m = Model("Equipment")
GOLD = "ffc65a"


def oval(center, radius, color, detail=16, mat="Cord", skew=0.0):
    v, u = np.meshgrid(
        np.linspace(-pi * 0.5, pi * 0.5, detail // 2 + 1), np.linspace(0, TAU, detail + 1), indexing="ij"
    )
    n = np.stack([np.cos(v) * np.cos(u), np.cos(v) * np.sin(u), np.sin(v)], -1)
    p = n * np.asarray(radius)
    p[:, :, 0] += skew * n[:, :, 2]
    nn = n / np.asarray(radius)
    nn[:, :, 2] -= nn[:, :, 0] * skew / radius[2]
    nn /= np.linalg.norm(nn, axis=-1, keepdims=True)
    m.grid(p + center, mat, (0.87 + 0.13 * np.sin(v))[..., None] * rgb(color), norm=nn)


def strand(points, size, col, mat="Cord", sides=7):
    m.tube(points, size, mat, col, sides, True)


def carpenter():
    m.group = "RepairHammer"
    m.rod([0, 0, -0.157], [0, 0, 0.326], [0.038, 0.029], "Oak", "965224", 12)
    m.rod([-0.151, 0, 0.26], [0.145, 0, 0.26], 0.102, "Oak", "c68744", 14)
    for t in (-0.129, 0.096):
        m.rod([t, 0, 0.26], [t + 0.034, 0, 0.26], 0.108, "Bronze", "534236", 14)
    m.rod([0, 0, -0.16], [0, 0, -0.126], 0.042, "Bronze", GOLD)
    m.group = "Timber"
    patch_board(m)
    m.group = "Stage"
    for x in (-0.22, 0, 0.22):
        m.box([x, 0, -0.054], [0.211, 1.57, 0.108], "Oak", "ac6839")
    for side in (-1, 1):
        y = side * 0.655
        m.box([0, y, -0.123], [0.7, 0.113, 0.066], "Oak", "552e24")
        for x in (-0.263, 0.263):
            m.rod([x, y, -0.14], [0, y, 0.29], 0.025, "Hemp", "c5955f")
        m.rod([0, y, 0.241], [0, y, 0.321], 0.055, "Bronze", "bf8b42")
    for label in ("L", "R"):
        m.group = "Line" + label
        m.rod([0, 0, 0], [0, 0, 1], 0.023, "Hemp", "c49965")


def cutlass():
    m.group = "Cutlass"
    m.rod([-0.179, 0, 0], [0.164, 0, 0], 0.053, "Oak", "3c2018", 14)
    oval([-0.175, 0, 0], [0.071, 0.078, 0.081], GOLD, 16, "Bronze")
    m.rod([0.119, 0, 0], [0.168, 0, 0], [0.12, 0.093], "Bronze", GOLD, 20)
    strand(
        [
            [-0.157, 0, 0],
            [-0.148, 0, -0.126],
            [-0.05, 0, -0.16],
            [0.086, 0, -0.163],
            [0.168, 0, -0.113],
            [0.138, 0, 0.116],
            [0.112, 0, 0.163],
        ],
        [0.022, 0.027, 0.029, 0.035, 0.045, 0.033, 0.021],
        GOLD,
        "Bronze",
        12,
    )
    t = np.array([0, 0.1, 0.34, 0.57, 0.72, 0.82, 0.9, 0.96, 1])
    thickness = np.interp(t, [0, 0.79, 0.94, 1], [1, 0.93, 0.61, 0.01])
    for side in (1, -1):

        def line(z, w, side=side):
            return np.stack(
                [0.151 + 1.098 * t, side * w * thickness, 0.136 * t**3 - 0.041 * t + z * thickness], axis=-1
            )

        rows = [line(-0.064, 0), line(-0.036, 0.018), line(0.012, 0.021), line(0.028, 0.013), line(0.056, 0)]
        for i, colour in enumerate(["fffaf1", "adc8d7", "657989", "ddeaf1"]):
            m.grid(rows[i : i + 2], "Bronze", colour, flip=side > 0)


def flintlock():
    m.group = "Flintlock"
    strand(
        [[-0.108, 0, -0.16], [-0.036, 0, -0.095], [0, 0, 0.015], [0.12, 0, 0.035], [0.39, 0, 0.036]],
        [0.054, 0.063, 0.069, 0.055, 0.038],
        "a25429",
        "Oak",
        16,
    )
    oval([-0.107, 0, -0.157], [0.074, 0.07, 0.056], "ecae53", 14, "Bronze")
    m.rod([-0.015, 0, 0.086], [0.501, 0, 0.086], [0.057, 0.043], "Bronze", "3d464e", 16)
    m.rod([0.494, 0, 0.086], [0.508, 0, 0.086], 0.033, "Cord", "171318", 16)
    for x, r in [(0.016, 0.061), (0.181, 0.057), (0.355, 0.053), (0.463, 0.054)]:
        m.rod([x, 0, 0.086], [x + 0.028, 0, 0.086], r, "Bronze", "e2a454", 16)
    strand(
        [[0.018, 0, -0.063], [0.11, 0, -0.081], [0.148, 0, -0.05], [0.151, 0, 0.018]], 0.013, GOLD, "Bronze"
    )
    m.rod([0.1, 0, 0.019], [0.089, 0, -0.052], 0.009, "Bronze", "403327")
    m.box([0.105, -0.045, 0.071], [0.143, 0.046, 0.058], "Bronze", "d49b56")
    strand([[0.058, -0.055, 0.067], [0.013, -0.055, 0.163], [0.079, -0.055, 0.18]], 0.019, "554336", "Bronze")
    m.box([0.087, -0.055, 0.173], [0.044, 0.037, 0.047], "Bronze", "858384")


def telescope():
    m.group = "Spyglass"
    for start, end, radius, colour in [
        (-0.047, 0.055, 0.052, "382925"),
        (0.055, 0.17, 0.06, "db9b53"),
        (0.17, 0.318, 0.077, "915232"),
        (0.318, 0.556, 0.098, "38555a"),
    ]:
        m.rod([start, 0, 0], [end, 0, 0], radius, "Bronze", colour, 22)
        m.rod([end - 0.032, 0, 0], [end + 0.002, 0, 0], radius + 0.009, "Bronze", GOLD, 22)
    m.rod([0.549, 0, 0], [0.563, 0, 0], 0.083, "Cord", "152732", 22)
    oval([0.565, 0, 0], [0.019, 0.075, 0.075], "3c9da9", 22)
    oval([0.58, 0.023, 0.03], [0.008, 0.014, 0.027], "f5ffff", 12)


def ship_parts():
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


if __name__ == "__main__":
    ship_parts()
    carpenter()
    cutlass()
    flintlock()
    telescope()
    m.save()
