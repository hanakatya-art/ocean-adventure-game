"""Generate seamless original material maps and ocean micro-normals."""

import numpy as np
from geometry import OUT, TAU
from PIL import Image
from scipy.ndimage import map_coordinates

rng = np.random.default_rng(1497)


def coords(w, h):
    global x, y, shape
    shape = (h, w)
    y, x = np.mgrid[0:h, 0:w] / np.array([h, w])[:, None, None]


def grain(h, w=0, warp=0):
    seed = rng.normal(0, 1, (h, w or h))
    return map_coordinates(seed, [(y + warp) * h, x * (w or h)], order=3, mode="grid-wrap")


def save(name, px):
    Image.fromarray(np.uint8(np.clip(px * 255 + 0.5, 0, 255))).save(
        OUT / "Maps" / (name + ".png"), compress_level=6
    )


def channel(a):
    return np.broadcast_to(a, shape)


def normal(z, k):
    dx = (np.roll(z, -1, 1) - np.roll(z, 1, 1)) * k
    dy = (np.roll(z, -1, 0) - np.roll(z, 1, 0)) * k
    n = np.stack([-dx, -dy, channel(1)], axis=-1)
    return n / np.linalg.norm(n, axis=-1, keepdims=True)


def surface(name, color, z, rough, k, ao=1.0, metal=1.0):
    save(name + "_Color", color)
    save(name + "_Normal", normal(z, k) * 0.5 + 0.5)
    save(name + "_Surface", np.stack([channel(ao), channel(rough), channel(metal)], -1))


def rgb(v, c):
    return v[..., None] * np.asarray(c)


coords(1024, 512)
warp = 0.011 * grain(6, 4) + 0.003 * grain(16, 8)
for px, py in ((0.31, 0.47), (0.73, 0.28), (0.72, 0.84), (0.12, 0.09)):
    dx = (x - px) * 0.9
    dy = y - py
    warp += dy * np.exp(-((dx / 0.065) ** 2 + (dy / 0.045) ** 2)) * 1.9
streak = grain(85, 8, warp)
fine = grain(260, 48, warp)
knots = grain(30, 9, warp)
rings = np.sin(TAU * (y + warp) * 67 + streak * 0.68 + knots * 0.9)
scrape = grain(500, 1000)
pores = np.clip(-fine - 1, 0, 1) ** 2
light = 0.905 + 0.05 * knots + 0.063 * streak + 0.052 * fine + 0.028 * scrape + 0.036 * rings - 0.175 * pores
z = 0.35 * streak + 0.053 * fine + 0.019 * scrape + 0.136 * rings - 0.22 * pores
surface(
    "Oak", rgb(light, [1.0, 0.975, 0.935]), z, 0.87 + 0.067 * fine + 0.047 * knots, 0.48, 0.98 - 0.2 * pores
)
coords(256, 256)
a = grain(10)
b = grain(38)
d = grain(245)
patina = np.clip(a * 0.52 + 0.2 * b - 0.32, 0, 1)
surface(
    "Metal",
    rgb(0.94 + 0.032 * a + 0.038 * d, [1, 1, 1]) - rgb(patina, [0.31, 0.19, 0.11]),
    0.08 * d + 0.18 * b + 0.02 * a,
    0.68 + 0.26 * patina + 0.08 * d,
    0.41,
    0.98 - 0.055 * b,
    1 - 0.28 * patina,
)
coords(512, 512)
thread = np.sin(TAU * 94 * x) * np.cos(TAU * 94 * y)
a = grain(9)
b = grain(45)
d = grain(380)
surface(
    "Canvas",
    rgb(0.955 + 0.027 * a + 0.028 * b + 0.05 * thread + 0.021 * d, [1, 0.99, 0.95]),
    0.38 * thread + 0.18 * d + 0.35 * b,
    0.94 + 0.045 * b,
    0.27,
)
coords(256, 256)
u = TAU * (3 * x + 2 * y)
braid = np.sin(u) * 0.5 + 0.5
fiber = grain(150, 50, 0.14 * np.sin(TAU * x))
hair = np.sin(u * 11 + 0.5 * fiber)
surface(
    "Hemp",
    rgb(0.865 + 0.056 * fiber + 0.07 * hair - 0.31 * braid**4, [1, 0.974, 0.922]),
    -0.77 * braid + 0.15 * hair + 0.077 * fiber,
    0.89 + 0.064 * fiber,
    0.95,
    0.98 - 0.28 * braid**5,
)
coords(1024, 1024)
warp = grain(9) * 0.017
base = grain(6, 7, warp)
detail = grain(52, 58, warp)
rough = grain(292)
dust = grain(970)
ridge = grain(18, 14, warp) + 0.15 * detail
cracks = np.exp(-np.abs(ridge) * 21)
tone = 0.87 + 0.047 * base + 0.07 * detail + 0.05 * rough + 0.067 * dust - 0.34 * cracks
surface(
    "Basalt",
    rgb(tone, [1.0, 0.993, 0.986]),
    0.84 * base + 0.47 * detail + 0.15 * rough + 0.07 * dust - 0.36 * cracks,
    0.89 + 0.04 * detail + 0.048 * rough,
    0.87,
    0.96 - 0.26 * cracks,
)
coords(512, 512)
fine = grain(509)
r = grain(13)
streak = np.sin(TAU * 18 * (y + 0.018 * grain(5, 4)))
surface(
    "Beach",
    rgb(0.95 + 0.052 * fine + 0.025 * r + 0.012 * streak, [1, 0.99, 0.969]),
    0.14 * fine + 0.18 * streak + 0.3 * r,
    0.92 + 0.035 * r,
    0.47,
)
a = grain(9)
b = grain(66)
c = grain(143)
d = grain(42, 113)
swell = 1.17 * grain(23) + 0.26 * b + 0.103 * c + 0.14 * d
n = normal(swell, 0.82)
save(
    "Ripples",
    np.stack([n[:, :, 0] * 0.5 + 0.5, n[:, :, 1] * 0.5 + 0.5, 0.5 + 0.24 * a + 0.12 * b + 0.07 * c], -1),
)
print("Original tile maps ready")
