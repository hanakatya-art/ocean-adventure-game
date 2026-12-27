"""Use the same 50 cm samples for the islands, nautical chart and hull contacts."""

import json

import numpy as np
from geometry import OUT, TAU, Model, rgb, unit
from PIL import Image
from scipy.ndimage import distance_transform_edt, gaussian_filter

rng = np.random.default_rng(1656)
centres = json.loads((OUT / "Layout.json").read_text())
size = 1024
floor = np.full((size, size), -10.0)


def fade(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def noise(shape, sigma):
    field = gaussian_filter(rng.normal(size=shape), sigma)
    return field / field.std()


def peak(x, y, w, d, a, n=2.0):
    u = (np.abs(x / w) ** n + np.abs(y / d) ** n) ** (1 / n)
    return np.clip((1.0 - u) * 2.7, 0.0, 1.0) * np.maximum(0.0, 1.0 - u**1.7) ** 0.53 * a


def relief(name, x, y):
    n1 = noise(x.shape, 12)
    n2 = noise(x.shape, 4)
    n3 = noise(x.shape, 1)
    a = x + 0.82 * n1 + 0.3 * n2
    b = y + 0.88 * noise(x.shape, 9) + 0.22 * n3
    bed = 4 - 0.24 * np.hypot(a * 0.86, b)
    if name == "BellRock":
        bed = 4.51 - 0.23 * np.hypot(a * 0.79, b) + 1.11 * np.sin(0.124 * a + 0.26) - 0.38 * np.sin(0.31 * b)
        rock = np.maximum(peak(a - 6, b - 5, 10.3, 10.9, 20.0, 2.65), peak(a + 3, b - 2, 7, 8, 13.3))
        rock = np.maximum(rock, peak(a - 16, b - 6, 6.7, 8.1, 8.4, 3.1))
    elif name == "Crescent":
        bed = np.minimum(4.46 - 0.173 * np.hypot(a * 0.83, b), 0.213 * np.hypot(a - 2, (b + 9) * 0.87) - 2.91)
        rock = np.maximum(peak(a + 17, b - 6, 7.1, 9.9, 8.4, 2.3), peak(a + 22, b + 2, 6.0, 5.0, 4.4))
        rock = np.maximum(rock, peak(a - 14, b - 11, 5, 6, 5))
    elif name == "Needles":
        bed = 2.39 - 0.144 * np.hypot(a * 0.68, b)
        rock = 0
        for rx, ry, w, d, h in [
            (-15, 3, 6.8, 10.0, 17.8),
            (-7, 6, 5.5, 8.8, 24.8),
            (0.3, 1, 7.7, 6.4, 31.3),
            (6, 3, 5.2, 7, 18.9),
            (10, -2, 5.1, 7, 13.0),
            (19, -9, 6.7, 3.1, 5.4),
            (14, 6, 4, 4, 6),
        ]:
            rock = np.maximum(rock, peak(a - rx, b - ry, w, d, h, 2.37))
    else:
        bed = 1.9 - 0.39 * np.hypot(a, b)
        rock = np.maximum(peak(a, b, 5.1, 4.3, 5.7, 2.4), peak(a + 5, b + 2, 2.9, 2.5, 2.1))
    # Rock faces are cut into layers and broken up by weathering.
    stone = fade(0.1, 2.2, rock)
    z = bed + rock + (0.41 * n1 + 0.18 * n2 + 0.074 * n3) * (0.55 + stone)
    z += stone * (0.76 * np.sin(z * 1.37 + 0.45 * n1) + 0.36 * np.sin(3.33 * z + n2) + 0.32 * n3 + 0.21 * n2)
    margin = np.minimum(abs(x).max() - np.abs(x), abs(y).max() - np.abs(y))
    z = np.minimum(z, -5 + margin * 0.95)
    return z, n1, n2, n3, stone


def terrain(m, kind, cx, cy, extent, strength=1):
    base = np.arange(-extent * 2, extent * 2) * 0.5 + 0.25
    x, y = np.meshgrid(base, base)
    z, n, h, f, s = relief(kind, x, y)
    z = z * strength
    ix = (x * 2 + 2 * cx + 512).astype(int)
    iy = (y * 2 + 2 * cy + 512).astype(int)
    floor[iy, ix] = np.maximum(floor[iy, ix], z)
    gy, gx = np.gradient(z, 0.5)
    slope = np.hypot(gx, gy)
    normal = unit(np.stack([-gx, -gy, np.ones_like(z)], -1))
    mask = (s > 0.12) | (slope > 0.91) | ((z < 1.14) & (h + n * 1.11 > 1.12))
    moss = fade(0.45, 1.92, z) * (1 - fade(0.43, 1.18, slope)) * (1 - fade(0.08, 0.82, s))
    wet = fade(-0.43, 0.8, z)
    dark = 0.48 + 0.52 * wet
    contact = np.clip(0.92 + 0.176 * (z - gaussian_filter(z, 3)) + 0.042 * f + 0.035 * n, 0.42, 1.08)
    cliff = rgb("766d60") * (0.76 + 0.115 * n + 0.076 * h + 0.019 * f + 0.069 * np.cos(3.2 * z))[..., None]
    sand = rgb("eed8ad") * (1 - moss[..., None]) + rgb("638043") * moss[..., None]
    tint = (cliff * mask[..., None] + sand * (~mask)[..., None]) * (contact * dark)[..., None]
    tint += (
        rgb("59603d")
        * (fade(0.28, 0.75, s) * fade(0.4, 1.0, normal[:, :, 2]) * np.maximum(0.0, n * 0.38))[..., None]
    )
    dx, dy = centres.get(kind, [0, 0])
    vertices = np.stack([x + cx - dx, y + cy - dy, z], -1).reshape(-1, 3)
    ids = np.arange(len(vertices)).reshape(z.shape)[:-1, :-1].reshape(-1, 1)
    w = x.shape[1]
    triangles = (ids + [0, 1, w, w, 1, w + 1]).reshape(-1, 3)
    triangles = triangles[z.ravel()[triangles].max(axis=1) > -3.2]
    stone = mask.ravel()[triangles].sum(axis=1) >= 2
    for use, material in [(stone, "Basalt"), (~stone, "Beach")]:
        if not use.any():
            continue
        keep, faces = np.unique(triangles[use], return_inverse=True)
        p = vertices[keep]
        uv = (p[:, :2] + p[:, 2, None] * [0.44, 0.734]) / (3.8 if material == "Basalt" else 4.6)
        m.add(p, faces.reshape(-1, 3), material, tint.reshape(-1, 3)[keep], uv, normal.reshape(-1, 3)[keep])
    if kind == "Reefs":
        return
    good = np.flatnonzero((z > 1.0) & (z < 5.0) & (slope < 0.59) & (s < 0.2))
    if not len(good):
        return
    samples = vertices[rng.permutation(good)]
    trees = []
    want = 18 if kind == "Crescent" else 12 if kind == "BellRock" else 5
    for p in samples:
        if any(np.linalg.norm(p - q) < 3.48 for q in trees):
            continue
        palm(m, p, rng.uniform(4.3, 9.05))
        trees.append(p)
        if len(trees) >= want:
            break
    for p in samples[: min(len(samples), 230)]:
        fronds(m, p - [0, 0, 0.15], rng.uniform(0.3, 1.58), int(rng.integers(5, 10)), False)


def palm(m, base, height):
    theta = rng.uniform(0, TAU)
    lean = np.array([np.cos(theta), np.sin(theta), 0.0])
    t = np.linspace(0, 1, 12)
    points = base + height * (
        (t - 0.038)[:, None] * [0, 0, 1] + (0.36 * t - 0.12 * t * t + 0.071 * np.sin(t * 4.0))[:, None] * lean
    )
    m.tube(points, 0.14 * (1.32 - 0.6 * t), "Bark", "9a7d58", 8)
    for p in points[2:-1:2]:
        m.rod(p - [0, 0, 0.03], p + [0, 0, 0.03], 0.155, "Bark", "6c5334", 7)
    top = points[-1]
    m.rod(top - [0, 0, 0.36], top + [0, 0, 0.31], [0.131, 0.235], "Bark", "767134", 7)
    fronds(m, top, height * 0.446, 15, True)


def fronds(m, p, radius, count, tree):
    for j in range(count):
        theta = j * 2.4 + rng.uniform(-0.31, 0.31)
        d = np.array([np.cos(theta), np.sin(theta), 0.0])
        b = np.array([-d[1], d[0], 0])
        spread = 0.71 if tree else 0.59
        lift = j / count * 1.16 - 0.48 if tree else rng.uniform(0.24, 1.1)
        size = rng.uniform(0.7, 1.14) * radius
        u = np.linspace(0, 1, 11 if tree else 4)
        arch = u * lift + 4 * u * (1 - u) * (0.37 if tree else 0.19)
        mid = p + size * (d * u[:, None] * spread + [0, 0, 1] * arch[:, None])
        width = np.sin(np.pi * u) ** 0.61 * rng.uniform(0.084, 0.142) * size
        if tree:
            width[1::2] *= rng.uniform(0.43, 0.85, len(width[1::2]))
        l = mid + width[:, None] * (b - [0, 0, 0.79])
        r = mid - width[:, None] * (b + [0, 0, 0.62])
        tint = rgb("82903c" if tree else "627a39") * rng.uniform(0.58, 1.37)
        col = (
            (0.43 + u * 0.66)[:, None, None]
            * tint[None, None, :]
            * np.array([0.77, 1.12, 0.96])[None, :, None]
        )
        m.grid(np.stack([r, mid, l], 1), "Canopy" if tree else "Leaves", col, flip=True)
        if tree:
            m.tube(mid[::2], np.linspace(0.029, 0.007, 6), "Cord", "aca149", 4)


if __name__ == "__main__":
    for name, (x, y) in centres.items():
        m = Model(name)
        terrain(m, name, x, y, 46)
        m.save()
    m = Model("Reefs")
    for x, y, r in [
        (61, -3, 1.0),
        (72, -9, 0.45),
        (-33, -72, 0.7),
        (-105, -23, 1.17),
        (-83, -123, 0.51),
        (116, 57, 0.89),
        (127, 64, 0.43),
        (-5, 151, 0.53),
        (-152, 131, 0.88),
    ]:
        terrain(m, "Reefs", x, y, 14, r)
    m.save()
    land = floor > 0.0
    outside = distance_transform_edt(~land) * 0.5
    signed = outside - distance_transform_edt(land) * 0.5
    grid = np.stack([128 + signed * 8, 32 + floor * 4], -1)
    (OUT / "Hazards.bin").write_bytes(np.clip(np.rint(grid), 0, 255).astype("u1").tobytes())
    reef = 1 - fade(0.15, 26, outside)
    foam = 1 - fade(0.43, 4.31, outside)
    shelf = np.stack([reef, foam, fade(-4.0, 1.0, floor)], -1)
    Image.fromarray((shelf * 255).astype("u1")).save(OUT / "Maps/Shelf.png")
