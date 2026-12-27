"""Bori, an original sea otter deckhand. Rigid articulation groups in metres."""

from math import pi

import numpy as np
from geometry import TAU, Model, patch_board, rgb

m = Model("Bori")
FUR, CHIN, CHEEK, SNOUT = "bb7040", "ffdfa2", "ef9267", "fff0c8"
NOSE, EYE, TONGUE = "391f1a", "241525", "d57372"
TEAL, INK, COAT, GOLD, RED, LEATHER = "156373", "10243a", "174155", "ffc65a", "e34228", "6f3624"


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


def trim(z, x, y, color=GOLD, r=0.013, offset=0.0):
    strand([[offset + x * np.cos(a), y * np.sin(a), z] for a in np.linspace(0, TAU, 44)], r, color)


def medal(x, z, width):
    def pos(y, h):
        return [x, width * y, z + width * h]

    strand(
        [pos(0.22 * np.cos(a), 0.68 + 0.22 * np.sin(a)) for a in np.linspace(0, TAU, 19)], width * 0.071, GOLD
    )
    for a, b in [((0, 0.46), (0, -0.77)), ((-0.51, 0.27), (0.51, 0.27))]:
        strand([pos(*a), pos(*b)], 0.084 * width, GOLD)
    for s in (-1, 1):
        strand([pos(0, -0.79), pos(s * 0.44, -0.63), pos(s * 0.78, -0.26)], 0.09 * width, GOLD)
        m.rod(pos(s * 0.67, -0.39), pos(s * 0.76, -0.09), [width * 0.2, 0.001], "Cord", GOLD)


def head():
    m.group = "Head"
    oval([0, 0, 1.364], [0.407, 0.486, 0.42], FUR, 36)
    for s in [-1, 1]:
        oval([0.002, s * 0.447, 1.52], [0.096, 0.138, 0.135], "8d432b", 20)
        oval([0.065, s * 0.47, 1.52], [0.052, 0.091, 0.084], "f09775", 20)
        if s == 1:
            strand(
                [
                    [0.078, 0.525 + 0.05 * np.cos(a), 1.422 + 0.062 * np.sin(a)]
                    for a in np.linspace(0, TAU, 19)
                ],
                0.012,
                GOLD,
                "Bronze",
            )
    oval([0.207, 0, 1.236], [0.225, 0.385, 0.247], CHIN, 30)
    for s in (-1, 1):
        oval([0.352, s * 0.216, 1.419], [0.065, 0.084, 0.118], EYE, 24)
        oval([0.395, s * 0.212, 1.409], [0.033, 0.064, 0.088], "331e19", 20)
        oval([0.418, s * 0.204, 1.426], [0.016, 0.048, 0.069], "130f14", 16)
        oval([0.433, s * 0.191, 1.463], [0.012, 0.026, 0.029], "ffffff", 12)
        oval([0.426, s * 0.235, 1.395], [0.008, 0.011, 0.012], "ffdfa6", 10)
        strand(
            [[0.332, s * 0.135, 1.563], [0.316, s * 0.209, 1.581], [0.288, s * 0.265, 1.555]],
            [0.008, 0.021, 0.008],
            "683621",
        )
        oval([0.326, s * 0.305, 1.302], [0.021, 0.061, 0.034], CHEEK, 16)
    oval([0.421, 0, 1.208], [0.023, 0.068, 0.045], "5a291f")
    oval([0.439, 0, 1.19], [0.012, 0.048, 0.023], TONGUE)
    oval([0.393, 0, 1.267], [0.092, 0.196, 0.088], SNOUT, 20)
    for s in (-1, 1):
        oval([0.393, s * 0.078, 1.273], [0.092, 0.131, 0.094], SNOUT, 22)
        for y, z in [(0.112, 1.277), (0.143, 1.25), (0.119, 1.233)]:
            oval([0.474 if y < 0.12 else 0.465, s * y, z], [0.009, 0.009, 0.009], "926044", 8)
        for i in range(2):
            strand(
                [
                    [0.428, 0.17 * s, 1.27 - 0.038 * i],
                    [0.417, s * 0.319, 1.287 - 0.047 * i],
                    [0.373, s * 0.445, 1.298 - 0.068 * i],
                ],
                [0.006, 0.004, 0.0015],
                "fcd398",
                sides=5,
            )
    oval([0.472, 0, 1.339], [0.062, 0.09, 0.051], NOSE, 20, skew=0.01)
    oval([0.519, -0.011, 1.365], [0.008, 0.034, 0.009], "be8466")
    oval([-0.025, 0, 1.702], [0.398, 0.446, 0.228], INK, 32)
    trim(1.72, 0.401, 0.446, RED, 0.043, -0.025)
    a = np.linspace(0, TAU, 85)

    def brim(r):
        lift = (0.5 + 0.5 * np.cos(a * 3)) ** 0.79
        radius = (0.402 + 0.16 * r) * (0.91 + 0.12 * lift)
        return np.stack(
            [np.cos(a) * radius - 0.014, np.sin(a) * radius * 1.04, 1.64 + r * (0.088 + 0.211 * lift)], -1
        )

    cap = np.array([brim(t) for t in np.linspace(0, 1, 8)])
    m.grid(cap, "Cord", COAT, flip=True)
    m.grid(cap - [0, 0, 0.012], "Cord", INK)
    strand(brim(1), 0.027, GOLD)
    strand(brim(0.8), 0.009, "da983a")
    oval([0.531, 0, 1.817], [0.041, 0.106, 0.117], TEAL, 24, skew=0.046)
    medal(0.592, 1.815, 0.086)

    def feather(t, k):
        width = 0.076 * np.sin(t * pi) ** 0.65 * k
        return [
            -0.096 - 0.24 * t - 0.09 * t * t,
            0.354 + 0.17 * t + width,
            1.743 + 0.43 * t + 0.038 * np.sin(t * 5 + s * 0.45) - 0.48 * width,
        ]

    for s in (-1, 1):
        for i in range(8):
            ts = np.linspace(i / 8, (i + 1) / 8, 5)
            q = [[feather(t + 0.024 * k * (1 - t), s * k) for k in (0.0, 0.9)] for t in ts]
            m.grid(q, "Leaves", "e84d2e" if s < 0 else "ff9250")
    strand([feather(t, 0) for t in np.linspace(0, 1, 14)], [0.014] * 13 + [0.004], GOLD)


def outfit():
    m.group = "Coat"
    oval([0, 0, 0.5], [0.219, 0.265, 0.22], INK, 24)
    oval([0, 0, 0.777], [0.242, 0.309, 0.334], TEAL, 28)
    oval([0.13, 0, 0.826], [0.131, 0.146, 0.209], SNOUT, 20)
    trim(0.582, 0.222, 0.285, INK, 0.056)
    trim(0.624, 0.211, 0.279, GOLD, 0.009)
    m.box([0.244, 0, 0.586], [0.037, 0.149, 0.104], "Bronze", GOLD)
    m.box([0.269, 0, 0.59], [0.014, 0.089, 0.05], "Cord", LEATHER)
    for s in (-1, 1):
        strand(
            [
                [0.194, s * 0.152, 0.952],
                [0.214, s * 0.115, 0.874],
                [0.222, s * 0.098, 0.75],
                [0.21, s * 0.109, 0.651],
            ],
            0.023,
            COAT,
        )
        for z in (0.697, 0.809, 0.909):
            oval([0.213, s * 0.146, z], [0.023, 0.022, 0.021], GOLD, 10, "Bronze")
        oval([0, s * 0.298, 0.96], [0.156, 0.115, 0.064], COAT)
        oval([0, s * 0.32, 0.958], [0.156, 0.12, 0.028], GOLD)
    oval([0, 0, 1.026], [0.28, 0.349, 0.116], "ae271d", 20)
    trim(1.036, 0.236, 0.30, RED, 0.063)
    oval([0.23, 0, 0.973], [0.089, 0.085, 0.072], "fa5034")
    strand([[0.25, 0, 0.983], [0.271, 0.066, 0.89], [0.28, 0.131, 0.854]], [0.054, 0.048, 0.032], RED)
    oval([-0.23, 0, 0.797], [0.027, 0.135, 0.135], INK)
    medal(-0.263, 0.796, 0.102)
    m.box([-0.186, -0.173, 0.606], [0.148, 0.204, 0.197], "Cord", LEATHER)
    m.box([-0.223, -0.17, 0.639], [0.11, 0.206, 0.106], "Cord", "a95229")
    oval([-0.283, -0.17, 0.627], [0.019, 0.021, 0.022], GOLD, 10, "Bronze")
    m.group = "Tail"
    strand(
        [[-0.096, 0, 0.481], [-0.266, 0, 0.413], [-0.419, 0, 0.338], [-0.59, 0, 0.302], [-0.712, 0, 0.32]],
        [0.079, 0.119, 0.108, 0.063, 0.017],
        FUR,
        sides=14,
    )
    m.group = "Scarf"
    for s in (-1, 1):
        k = np.linspace(0, 1, 11)
        ribbon = [
            [
                [
                    -0.218 - t * (0.38 + s * 0.083) + t * t * abs(w) * 0.05,
                    0.185 * t + 0.08 * s + 0.015 * w,
                    0.997 - 0.09 * t + 0.062 * np.sin(t * 5 + s * 0.45) + 0.064 * w,
                ]
                for w in (-1, 0, 1)
            ]
            for t in k
        ]
        m.grid(ribbon, "Leaves", RED if s > 0 else "c0271b")
    for s, label in [(1, "L"), (-1, "R")]:
        elbow = [0.028, s * 0.376, 0.73]
        m.group = "Sleeve" + label
        strand([[0, s * 0.315, 0.877], elbow], [0.106, 0.111], COAT, sides=14)
        oval(elbow, [0.11, 0.111, 0.111], COAT, 14)
        m.group = "Arm" + label
        strand([elbow, [0.098, s * 0.394, 0.579]], [0.111, 0.097], COAT, sides=14)
        strand([[0.082, s * 0.389, 0.64], [0.104, s * 0.395, 0.586]], 0.107, RED, sides=14)
        strand([[0.084, s * 0.393, 0.642], [0.095, s * 0.393, 0.628]], 0.111, GOLD, sides=14)
        oval([0.136, s * 0.397, 0.526], [0.119, 0.105, 0.122], "fff2c7")
        oval([0.2, s * 0.315, 0.549], [0.062, 0.061, 0.089], CHIN)
        m.group = "Leg" + label
        oval([0, s * 0.134, 0.372], [0.133, 0.121, 0.2], INK)
        strand([[0, s * 0.134, 0.101], [0, s * 0.134, 0.291]], [0.119, 0.127], LEATHER, sides=14)
        strand([[0, s * 0.134, 0.247], [0, s * 0.134, 0.293]], 0.135, "ac5732", sides=14)
        oval([0.053, s * 0.134, 0.115], [0.197, 0.122, 0.117], "673022")
        oval([0.051, s * 0.134, 0.045], [0.212, 0.126, 0.053], "321d20")
        oval([0.121, s * 0.134, 0.188], [0.04, 0.089, 0.027], GOLD, 12, "Bronze")


def carpenter():
    m.group = "Mallet"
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

        def line(z, w):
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


if __name__ == "__main__":
    outfit()
    head()
    carpenter()
    cutlass()
    flintlock()
    telescope()
    m.save()
