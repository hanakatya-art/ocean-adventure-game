"""Re-articulate Windward's yards and hatch without changing the restored GLB."""

import json
import struct
from pathlib import Path

import numpy as np

from geometry import Model, OUT

SOURCE = OUT / "Models" / "Windward.glb"


def parts(path: Path):
    raw = path.read_bytes()
    size = struct.unpack_from("<I", raw, 12)[0]
    spec = json.loads(raw[20 : 20 + size])
    start = 28 + size

    def stream(index, width, dtype="<f4"):
        item = spec["accessors"][index]
        block = spec["bufferViews"][item["bufferView"]]
        pos = start + block["byteOffset"] + item.get("byteOffset", 0)
        return np.frombuffer(raw, dtype, item["count"] * width, pos).reshape((-1, width))

    def xyz(index):
        p = stream(index, 3)
        return p[:, [0, 2, 1]] * [1, -1, 1]

    for mesh in spec["meshes"]:
        if mesh["name"] not in ("Rigging", "Deckboards", "Fittings"):
            continue
        for primitive in mesh["primitives"]:
            mat = spec["materials"][primitive["material"]]["name"]
            at = primitive["attributes"]
            p = xyz(at["POSITION"])
            n = xyz(at["NORMAL"])
            c = stream(at["COLOR_0"], 3)
            uv = stream(at["TEXCOORD_0"], 2) if "TEXCOORD_0" in at else np.zeros((len(p), 2))
            f = stream(primitive["indices"], 1, "<u4").reshape((-1, 3))
            yield mesh["name"], mat, np.column_stack([p, n, c, uv]), f


def add(model, name, mat, a, faces):
    if not len(faces):
        return
    ids, remap = np.unique(faces.ravel(), return_inverse=True)
    v = a[ids]
    model.group = name
    model.add(v[:, :3], remap.reshape(-1, 3), mat, v[:, 6:9], v[:, 9:11], v[:, 3:6])


def split_rig(model, mat, vertices, faces):
    # The original exporter emits complete lines, spars and end caps in
    # contiguous runs. Detect their boundaries from the index spans.
    spans = np.zeros(len(vertices), int)
    np.add.at(spans, faces.min(1), 1)
    np.add.at(spans, faces.max(1), -1)
    run = np.r_[0, (spans.cumsum()[:-1] == 0).cumsum()]
    component = run[faces[:, 0]]
    group = np.full(len(component), -1)
    if mat == "Oak":
        # Four square yards and the diagonal mizzen, each with two end caps.
        for yard in range(5):
            group[(component >= 208 + 3 * yard) & (component < 211 + 3 * yard)] = yard
        assert run.max() == 225
    elif mat == "Hemp":
        # Lift and robands rotate with each yard. Replace braces and sheets
        # with live lines whose other end remains fast to the ship.
        assert run.max() == 329
        for yard, (first, stride) in enumerate([(212, 4), (235, 3), (256, 4), (279, 3)]):
            group[(component >= first) & (component < first + 2 * stride)] = -2
            group[(component == first) | (component == first + stride)] = yard
            group[(component >= first + 2 * stride) & (component < first + 2 * stride + 15)] = yard
        group[component == 300] = 4
        group[(component == 301) | (component == 302)] = -2
    for n in range(-1, 5):
        add(model, "Stays" if n < 0 else f"Yard{n}", mat, vertices, faces[group == n])


def split_polygon(poly, axis, threshold, sign):
    # Interpolate the complete vertex including the original deck UVs.
    inside, outside = [], []
    previous = poly[-1]
    a = sign * (previous[axis] - threshold)
    for v in poly:
        b = sign * (v[axis] - threshold)
        if a * b < 0:
            cut = previous + a / (a - b) * (v - previous)
            inside.append(cut)
            outside.append(cut)
        if b >= 0:
            inside.append(v)
        if b <= 0:
            outside.append(v)
        previous, a = v, b
    return inside, outside


def open_deck(model, mat, v, f):
    # Real opening under the old central grating, not a camera cutaway.
    poly = v[f, :2]
    limits = ((0, 0.51, 1), (0, 2.03, -1), (1, -0.815, 1), (1, 0.815, -1))
    outside, inside = np.zeros(len(f), bool), np.ones(len(f), bool)
    for axis, threshold, sign in limits:
        distances = (poly[:, :, axis] - threshold) * sign
        outside |= distances.max(1) <= 0
        inside &= distances.min(1) >= 0
    add(model, "WeatherDeck", mat, v, f[outside])
    triangles = []
    for face in f[~(outside | inside)]:
        polygon = list(v[face])
        for plane in limits:
            if len(polygon) < 3:
                break
            polygon, cut = split_polygon(polygon, *plane)
            for i in range(2, len(cut)):
                triangles.append([cut[0], cut[i - 1], cut[i]])
    if triangles:
        a = np.array(triangles).reshape(-1, v.shape[1])
        add(model, "WeatherDeck", mat, a, np.arange(len(a)).reshape((-1, 3)))


def refit(model):
    for name, mat, v, f in parts(SOURCE):
        if name == "Rigging":
            split_rig(model, mat, v, f)
        elif name == "Deckboards":
            open_deck(model, mat, v, f)
        else:
            p = v[f, :3].mean(1)
            hatch = (abs(p[:, 0] - 1.27) < 0.9) & (abs(p[:, 1]) < 0.96)
            add(model, "DeckGear", mat, v, f[~hatch])
            add(model, "Grating", mat, v, f[hatch])

    model.group = "Grating"
    for y in (-0.62, 0.62):
        model.box([1.97, y, 2.234], [0.37, 0.078, 0.019], "Bronze", "d3a663")
        model.rod([2.11, y - 0.08, 2.224], [2.11, y + 0.08, 2.224], 0.042, "Bronze", "bf914b")
        for x in (1.84, 2.02):
            model.rod([x, y, 2.235], [x, y, 2.25], 0.016, "Bronze", "574a38")
    for y in (-0.185, 0.185):
        model.rod([0.49, y, 2.20], [0.49, y, 2.29], 0.025, "Bronze", "ad8242")
    model.rod([0.49, -0.20, 2.29], [0.49, 0.20, 2.29], 0.026, "Bronze", "daa75b")
    for line in range(18):
        model.group = f"Brace{line}"
        model.tube([[0, 0, 0], [0, 0, 1]], 0.022 if line < 8 else 0.016, "Hemp", "866343", 7)
    return model


if __name__ == "__main__":
    refit(Model("Refit")).save()
