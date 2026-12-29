"""Original props for the fishery voyage: bamboo tackle, silverfish, tidal bell and gate."""

import numpy as np
from geometry import TAU, Model, rgb

gold = "edba5f"
aged = "986336"
dark = "343832"
copper = "9b5731"
teal = "35838a"


def hoop(m, p, radius, tube, plane="yz", tint=gold, count=24, mat="Bronze"):
    t = np.linspace(0, TAU, count + 1)
    a = np.tile(np.array(p, float), (len(t), 1))
    a[:, "xyz".index(plane[0])] += radius * np.cos(t)
    a[:, "xyz".index(plane[1])] += radius * np.sin(t)
    m.tube(a, tube, mat, tint, 7)


def pole(m):
    m.group = "FishingRod"
    m.rod([-0.36, 0, 0], [0.19, 0, 0], [0.041, 0.035], "Oak", "935529", 14)
    m.rod([-0.34, 0, 0], [-0.122, 0, 0], 0.045, "Hemp", "58402e", 14)
    m.rod([-0.13, 0, 0], [0.127, 0, 0], 0.043, "Hemp", "ba764b", 14)
    for x in [-0.362, -0.135, 0.12]:
        m.rod([x, 0, 0], [x + 0.028, 0, 0], 0.049, "Bronze", gold, 14)
    x = np.linspace(0.15, 2.38, 32)
    m.tube(
        np.stack([x, x * 0, -0.157 * (x / 2.38) ** 2], -1),
        np.linspace(0.034, 0.009, len(x)),
        "Oak",
        "e7a854",
        10,
        True,
    )
    for t in np.linspace(0.19, 2.34, 7):
        z = -0.157 * (t / 2.38) ** 2
        r = 0.046 - 0.012 * t
        m.rod([t, 0, z], [t + 0.032, 0, z], r, "Paint", "7e2721")
        m.rod([t + 0.032, 0, z], [t + 0.043, 0, z], r, "Bronze", gold)
        hoop(m, [t, 0, z - r * 1.41], r * 0.65, 0.006, count=12)
    m.rod([0.065, 0, -0.014], [0.065, 0, -0.141], 0.019, "Bronze", aged)
    m.rod([0.065, -0.059, -0.123], [0.065, 0.078, -0.123], 0.076, "Hemp", "ded7b6", 18)
    for s in (-1, 1):
        m.rod([0.065, 0.056 * s, -0.123], [0.065, 0.088 * s, -0.123], 0.102, "Bronze", gold, 20)
        m.rod([0.065, 0.086 * s, -0.123], [0.065, 0.11 * s, -0.123], 0.067, "Paint", teal, 16)
    m.rod([0.065, 0.11, -0.123], [0.122, 0.124, -0.053], 0.016, "Bronze", gold)
    m.rod([0.122, 0.119, -0.053], [0.122, 0.185, -0.053], 0.027, "Oak", "703421")
    m.group = "Leader"
    m.rod([0, 0, 0], [0, 0, 1], 0.006, "Cord", "f4e2b2", 6)
    m.group = "Bobber"
    m.rod([0, 0, -0.146], [0, 0, 0.185], 0.014, "Oak", "ffca77", 10)
    m.rod([0, 0, 0.169], [0, 0, 0.263], 0.02, "Cord", "ff5a22", 9)
    for s, color in [(-1, "fff5d6"), (1, "ff4f25")]:
        m.tube(
            [[0, 0, s * q] for q in (0, 0.038, 0.069, 0.095, 0.105)],
            [0.082, 0.076, 0.062, 0.041, 0.016],
            "Cord",
            color,
            14,
            True,
        )
    hoop(m, [0, 0, 0.01], 0.083, 0.008, "xy", gold)


def silverfish(m):
    m.group = "Silverfish"
    # The tip of the mouth is at the origin of the hook.
    x = np.array([-0.86, -0.8, -0.74, -0.68, -0.61, -0.52, -0.42, -0.30, -0.22, -0.14, -0.07, -0.019, 0.0])
    r = np.array([0.025, 0.036, 0.046, 0.072, 0.112, 0.153, 0.181, 0.178, 0.155, 0.126, 0.081, 0.035, 0.012])
    a = np.linspace(0, TAU, 33)
    X, A = np.meshgrid(x, a)
    Y, Z = r * np.cos(A) * 0.61, r * np.sin(A)
    pattern = 0.84 + 0.12 * np.cos(44 * X + np.sin(8 * A))
    c = rgb("defcff") * (1.0 - np.clip((np.sin(A) + 0.06) * 1.3, 0.0, 1.0)[..., None])
    c += rgb("136180") * np.clip((np.sin(A) + 0.06) * 1.3, 0.0, 1.0)[..., None]
    m.grid(np.stack([X, Y, Z], -1), "Glass", c * pattern[..., None], flip=True)
    for s in (-1, 1):
        for off, rad, color in [(0.066, 0.043, "f2dc85"), (0.076, 0.033, "1a2b44"), (0.082, 0.011, "ffffff")]:
            dx = 0.009 if color == "ffffff" else 0
            m.rod(
                [-0.137 + dx, s * off, 0.044 + dx],
                [-0.137 + dx, s * (off + 0.009), 0.044 + dx],
                rad,
                "Glass",
                color,
                16,
            )
        m.tube(
            [
                [-0.21, s * 0.081, 0.094],
                [-0.255, s * 0.105, 0.04],
                [-0.237, s * 0.094, -0.066],
                [-0.195, s * 0.067, -0.114],
            ],
            0.007,
            "Cord",
            "5a9091",
            6,
        )
        m.tube(
            [
                [-0.224, s * 0.094, 0.008],
                [-0.35, s * 0.113, 0.004],
                [-0.52, s * 0.103, 0.015],
                [-0.69, s * 0.04, 0.009],
            ],
            0.008,
            "Cord",
            "ffe58c",
            6,
        )
        for i in range(6):
            p = -0.286 - i * 0.061
            for j in range(3):
                z = 0.042 + 0.027 * j
                y = 0.61 * np.sqrt(max(0.0001, np.interp(p, x, r) ** 2 - z * z))
                m.rod([p, y * s, z], [p, (y + 0.006) * s, z], 0.011, "Glass", "90dded", 6)

    def fin(start, tip, stop):
        m.add([start, tip, stop], [[0, 1, 2]], "Canvas", "478da2", [[0, 0], [0.4, 1], [1, 0]])
        for u in np.linspace(0.12, 1.0, 6):
            m.rod(np.array(start) * (1 - u) + np.array(stop) * u, tip, [0.004, 0.0015], "Cord", "9fcbca", 5)

    for s in (-1, 1):
        fin([-0.785, 0, 0.023 * s], [-1.087, 0, 0.172 * s], [-0.962, 0, 0])
        fin([-0.249, s * 0.081, -0.046], [-0.49, s * 0.171, -0.113], [-0.37, s * 0.083, -0.072])
    fin([-0.235, 0, 0.124], [-0.497, 0, 0.266], [-0.612, 0, 0.096])
    fin([-0.461, 0, -0.114], [-0.621, 0, -0.196], [-0.589, 0, -0.071])


def tower(m, y):
    rng = np.random.default_rng(9073 + int(y * 10))
    for k in range(8):
        w = 1.53 + 0.036 * rng.normal()
        h = 0.913
        z = -0.48 + k * 0.92
        m.box(
            [0, y, z], [2.45, w, h], "Basalt", "817e71" if k % 2 else "939183", rotation=0.021 * rng.normal()
        )
        for s in (-1, 1):
            m.box([1.236 * s, y, z], [0.14, w * 0.79, h * 0.89], "Basalt", "8a877b")
            m.box([1.324 * s, y, z], [0.056, w * 0.46, h * 0.893], "Basalt", "635d4c")
    for z in (1.53, 5.65, 6.37):
        m.box([0, y, z], [2.87, 1.97, 0.25], "Basalt", "bbb299")
        m.box([0, y, z + 0.16], [2.82, 1.88, 0.075], "Bronze", aged)
    for s in (-1, 1):
        m.rod([1.37 * s, y, 1.52], [1.37 * s, y, 6.51], 0.08, "Bronze", "9a783e", 12)
        for z in [2.03, 3.15, 4.27, 5.35]:
            m.box(
                [1.4 * s, y, z],
                [0.138, 0.408, 0.408],
                "Bronze",
                teal,
                basis=np.array([[1, 0, 0], [0, 0.707, 0.707], [0, -0.707, 0.707]]),
            )
            m.group = "Inlay"
            m.rod([1.47 * s, y, z], [1.495 * s, y, z], 0.112, "Glass", "66ffdb", 8)
            m.group = "Gate"
    for k in range(12):
        a = rng.uniform(0, TAU)
        xoff = 1.2 * np.cos(a)
        p = y + 0.94 * np.sin(a)
        m.rod([xoff, p, -1], [xoff * 0.82, p, rng.uniform(0.8, 2.5)], [0.52, 0.19], "Basalt", "62675d", 7)


def arch(m):
    m.group = "Gate"
    # An arch of individual wedge-shaped voussoirs with patinated metal inlay.
    tower(m, -3.15)
    tower(m, 3.15)
    for k in range(15):
        angles = np.array([k + 0.008, k + 0.992]) * np.pi / 15.0
        radius = np.array([2.39, 4.07 if k == 7 else 3.85])
        corners = [
            np.array([s * 1.23, r * np.cos(a), 6.5 + r * np.sin(a)])
            for s in (-1, 1)
            for r in radius
            for a in angles
        ]
        for i, j, a, b in [
            (1, 0, 3, 2),
            (4, 5, 6, 7),
            (0, 4, 2, 6),
            (5, 1, 7, 3),
            (2, 6, 3, 7),
            (4, 0, 5, 1),
        ]:
            m.add(
                [corners[n] for n in (i, j, a, b)],
                [[0, 2, 1], [2, 3, 1]],
                "Basalt",
                "988f74" if k % 2 else "a8a18d",
                [[0, 0], [1, 0], [0, 1], [1, 1]],
            )
    for s in (-1, 1):
        for r, w, col in [(2.42, 0.12, "958563"), (3.75, 0.135, "b59153"), (3.12, 0.08, "335350")]:
            a = np.linspace(0, np.pi, 32)
            m.tube(np.stack([a * 0 + s * 1.26, r * np.cos(a), 6.5 + r * np.sin(a)], -1), w, "Bronze", col, 8)
        for k in range(15):
            a = (k + 0.5) * np.pi / 15
            y, z = 3.1 * np.cos(a), 6.5 + 3.1 * np.sin(a)
            m.rod([s * 1.25, y, z], [s * 1.36, y, z], 0.226, "Bronze", aged, 8)
            m.group = "Inlay"
            m.rod([s * 1.36, y, z], [s * 1.4, y, z], 0.128, "Glass", "8ffff2", 8)
            m.group = "Gate"
    m.rod([0, 0, 8.15], [0, 0, 9.44], 0.195, "Bronze", dark, 18)
    hoop(m, [0, 0, 8.23], 0.35, 0.064, "yz", gold)
    m.group = "TideBell"
    profile = [
        (8.1, 0.21),
        (7.92, 0.37),
        (7.74, 0.66),
        (7.54, 0.71),
        (7.30, 0.75),
        (7.08, 0.77),
        (6.81, 0.85),
        (6.48, 0.98),
        (6.36, 1.18),
        (6.27, 1.21),
        (6.21, 1.22),
        (6.19, 1.1),
        (6.38, 0.85),
        (7.71, 0.51),
    ]
    m.tube([[0, 0, z] for z, _ in profile], [r for _, r in profile], "Bronze", "ce9f51", 42)
    for z, r in [(6.24, 1.21), (6.44, 1.04), (6.55, 0.966), (7.62, 0.686), (7.72, 0.67)]:
        hoop(m, [0, 0, z], r, 0.043, "xy", "f7db8e", 40)
    m.rod([0, 0, 7.5], [0, 0, 5.91], 0.099, "Bronze", dark, 18)
    m.rod([0, 0, 6.09], [0, 0, 5.76], [0.19, 0.27], "Bronze", "a4803f", 16)
    for s in (-1, 1):
        # The fish on the scales is repeated on the front of the bell.
        fish = [
            [0.83 * s, dy, 7.1 + dz]
            for dy, dz in [
                (-0.412, 0),
                (-0.114, -0.21),
                (0.21, 0),
                (-0.114, 0.21),
                (0.423, 0.205),
                (0.423, -0.205),
            ]
        ]
        m.add(
            fish,
            [[0, 1, 2], [2, 3, 0], [2, 5, 4]],
            "Canvas",
            "4cd4b9",
            [[0, 0.5], [0.4, 0], [0.65, 0.5], [0.4, 1], [1, 1], [1, 0]],
        )


if __name__ == "__main__":
    gear = Model("Angler")
    pole(gear)
    silverfish(gear)
    gear.save()
    ruin = Model("TideGate")
    arch(ruin)
    ruin.save()
