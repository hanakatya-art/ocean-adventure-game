"""Original model builder. +X bow, +Y port, +Z up. Output is standard Y-up glTF."""

import json
import struct
from collections import defaultdict
from pathlib import Path

import numpy as np

OUT = Path(__file__).resolve().parents[2] / "Content" / "FirstSea"
for part in ("Models", "Maps"):
    (OUT / part).mkdir(exist_ok=True, parents=True)
TAU = np.pi * 2
MATERIALS = json.loads((OUT / "Surfaces.json").read_text())
HIDDEN = {"RepairHammer", "Cutlass", "Flintlock", "Spyglass", "Timber", "Stage", "LineL", "LineR", "Bullseye"}


def rgb(c):
    if not isinstance(c, str):
        return np.asarray(c, dtype=float)
    return (np.frombuffer(bytes.fromhex(c.strip("#")), dtype=np.uint8) / 255.0) ** 2.2


def unit(a):
    return a / np.maximum(1.0e-10, np.linalg.norm(a, axis=-1, keepdims=True))


def axis(frame):
    a = unit(np.asarray(frame, float))
    b = unit(np.cross(a, [0.0, 0.0, 1.0] if abs(a[2]) < 0.9 else [0.0, 1.0, 0.0]))
    return b, np.cross(a, b)


def normals(p, f):
    n = np.zeros_like(p)
    tri = p[f]
    fn = np.cross(tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0])
    for i in range(3):
        np.add.at(n, f[:, i], fn)
    n[np.linalg.norm(n, axis=1) < 1.0e-9] = [0.0, 0.0, 1.0]
    return unit(n)


def tangents(p, n, uv, f):
    tri = p[f]
    tex = uv[f]
    a, b = tri[:, 1] - tri[:, 0], tri[:, 2] - tri[:, 0]
    s, t = tex[:, 1] - tex[:, 0], tex[:, 2] - tex[:, 0]
    det = s[:, 0] * t[:, 1] - s[:, 1] * t[:, 0]
    tan = np.zeros_like(p)
    sign = np.zeros(len(p))
    direction = (a * t[:, 1, None] - b * s[:, 1, None]) * np.sign(det[:, None])
    for i in range(3):
        np.add.at(tan, f[:, i], direction)
        np.add.at(sign, f[:, i], np.sign(det))
    tan -= n * (tan * n).sum(axis=-1, keepdims=True)
    bad = np.linalg.norm(tan, axis=-1) < 1.0e-8
    normal = n[bad]
    other = np.zeros_like(normal)
    other[np.arange(len(other)), np.argmin(np.abs(normal), axis=1)] = 1.0
    tan[bad] = np.cross(normal, other)
    return np.column_stack([unit(tan), np.where(sign < 0, -1.0, 1.0)])


def gl_axis(p):
    return np.column_stack((p[:, 0], p[:, 2], -p[:, 1]))


class Model:
    def __init__(self, name):
        self.name = self.group = name
        self.parts = defaultdict(list)

    def add(self, p, f, mat, tint, uv=None, norm=None):
        p = np.asarray(p, float).reshape(-1, 3)
        f = np.asarray(f, int).reshape(-1, 3)
        uv = p[:, :2] if uv is None else np.asarray(uv, float).reshape(-1, 2)
        n = normals(p, f) if norm is None else unit(np.asarray(norm, float).reshape(-1, 3))
        c = np.broadcast_to(rgb(tint).reshape(-1, 3), p.shape).clip(0, 1)
        self.parts[self.group, mat].append((p, f, n, c, uv))

    def grid(self, p, mat, tint, uv=None, flip=False, norm=None):
        p = np.asarray(p)
        rows, cols = p.shape[:2]
        k = np.arange(rows * cols).reshape(rows, cols)[:-1, :-1].reshape(-1, 1)
        f = (k + [0, 1, cols, 1, cols + 1, cols]).reshape(-1, 3)
        self.add(p, f[:, ::-1] if flip else f, mat, tint, uv, norm)

    def box(self, center, size, mat="Oak", tint="bc7742", rotation=0.0, basis=None):
        c, s = np.cos(rotation), np.sin(rotation)
        if basis is None:
            basis = np.array([[c, s, 0], [-s, c, 0], [0, 0, 1.0]])
        dims = np.asarray(size)
        half = dims[:, None] * basis * 0.5
        v = []
        f = []
        uv = []
        for i in range(3):
            a, b = (i + 1) % 3, (i + 2) % 3
            for sign in (-1, 1):
                mid = center + sign * half[i]
                start = len(v)
                for u, w in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
                    v.append(mid + sign * u * half[a] + w * half[b])
                    uv.append(
                        [u * dims[a] / 4, w * dims[b] * 1.1]
                        if dims[a] > dims[b]
                        else [w * dims[b] / 4, u * dims[a] * 1.1]
                    )
                f.extend(start + np.array([[0, 1, 2], [0, 2, 3]]))
        self.add(v, f, mat, tint, uv)

    def beam(self, a, b, width, depth, mat="Oak", tint="af7246"):
        a, b = np.array(a), np.array(b)
        d = unit(b - a)
        side, up = axis(d)
        self.box(
            (a + b) * 0.5, [np.linalg.norm(b - a), width, depth], mat, tint, basis=np.array([d, side, up])
        )

    def tube(self, path, radius, mat="Cord", tint="503322", sides=8, caps=False):
        path = np.array(path, float)
        r = np.broadcast_to(radius, (len(path),))
        delta = np.diff(path, axis=0)
        direction = unit(np.vstack([delta[0], delta]) + np.vstack([delta, delta[-1]]))
        normal, secondary = axis(direction[0])
        perp = np.cross(direction, normal)
        bad = np.linalg.norm(perp, axis=1) < 0.001
        perp[bad] = np.cross(direction[bad], secondary)
        perp = unit(perp)
        para = np.cross(perp, direction)
        theta = np.linspace(0, TAU, sides + 1)
        radial = np.cos(theta)[None, :, None] * para[:, None] + np.sin(theta)[None, :, None] * perp[:, None]
        pts = path[:, None] + radial * r[:, None, None]
        arc = np.cumsum(np.r_[0, np.linalg.norm(delta, axis=1)])
        uv = np.stack(np.meshgrid(theta * r.mean() * 2.6, arc / 1.9), -1)[..., ::-1]
        if mat == "Hemp":
            uv = np.stack(np.meshgrid(theta / TAU, arc / 0.44), -1)[..., ::-1]
        self.grid(pts, mat, tint, uv, norm=radial)
        if caps:
            for i in (0, -1):
                face = np.array([[0, k, k + 1] for k in range(1, sides - 1)])
                self.add(
                    pts[i, :-1],
                    face[:, ::-1] if i == 0 else face,
                    mat,
                    tint,
                    np.stack([np.cos(theta[:-1]), np.sin(theta[:-1])], -1) * r[i],
                )

    def rod(self, a, b, radius, mat="Oak", tint="926142", sides=10):
        self.tube([a, b], radius, mat, tint, sides, True)

    def save(self):
        GLB(self).write()


def patch_board(model):
    for i, (length, c) in enumerate([(1.94, "dd9958"), (2.06, "e1ae67"), (2.09, "d78e49"), (1.99, "dda25e")]):
        z = (i - 1.5) * 0.279
        model.box([0, 0, z], [0.107, length, 0.272], "Oak", c)
        for s in (-1, 1):
            model.rod([-0.048, s * 0.825, z], [-0.07, s * 0.825, z], 0.026, "Bronze", "48332a", 8)
    for s in (-1, 1):
        y = s * 0.33
        model.box([-0.067, y, 0], [0.031, 0.099, 1.07], "Bronze", "705447")
        for z in (-0.417, -0.125, 0.125, 0.417):
            model.rod([-0.079, y, z], [-0.094, y, z], 0.032, "Bronze", "e4b970", 8)


class GLB:
    def __init__(self, model):
        self.model = model
        self.blob = bytearray()
        self.data = {
            "asset": {"version": "2.0", "generator": "FirstSea procedural modeller"},
            "scene": 0,
            "scenes": [{"nodes": []}],
            "nodes": [],
            "meshes": [],
            "buffers": [],
            "bufferViews": [],
            "accessors": [],
            "materials": [],
            "images": [],
            "textures": [],
        }
        self.names = {}
        self.mat_ids = {}
        self.texture_ids = {}

    def insert(self, key, obj):
        index = len(self.data[key])
        self.data[key].append(obj)
        return index

    def block(self, raw):
        start = len(self.blob)
        self.blob.extend(raw)
        self.blob.extend(bytes((-len(self.blob)) % 4))
        return self.insert("bufferViews", {"buffer": 0, "byteOffset": start, "byteLength": len(raw)})

    def array(self, a, element=False, bounds=False):
        a = np.ascontiguousarray(a, dtype="<u4" if element else "<f4")
        assert np.isfinite(a).all()
        d = {
            "bufferView": self.block(a.tobytes()),
            "componentType": 5125 if element else 5126,
            "count": len(a),
            "type": "SCALAR" if element else "VEC" + str(a.shape[1]),
        }
        self.data["bufferViews"][d["bufferView"]]["target"] = 34963 if element else 34962
        if bounds:
            d.update(min=a.min(0).tolist(), max=a.max(0).tolist())
        return self.insert("accessors", d)

    def tex(self, name):
        if name not in self.texture_ids:
            i = self.insert(
                "images",
                {
                    "name": name,
                    "mimeType": "image/png",
                    "bufferView": self.block((OUT / "Maps" / (name + ".png")).read_bytes()),
                },
            )
            self.texture_ids[name] = self.insert("textures", {"source": i})
        return {"index": self.texture_ids[name]}

    def material(self, mat):
        if mat not in self.mat_ids:
            profile = MATERIALS[mat]
            pattern = profile["pattern"]
            pbr = {"roughnessFactor": profile["roughness"], "metallicFactor": profile["metallic"]}
            entry = {"name": mat, "pbrMetallicRoughness": pbr, "doubleSided": profile["twoSided"]}
            if pattern:
                pbr["baseColorTexture"] = self.tex(pattern + "_Color")
                entry["normalTexture"] = self.tex(pattern + "_Normal")
                pbr["metallicRoughnessTexture"] = self.tex(pattern + "_Surface")
                entry["occlusionTexture"] = pbr["metallicRoughnessTexture"]
            self.mat_ids[mat] = self.insert("materials", entry)
        return self.mat_ids[mat]

    def write(self):
        for (group, mat), chunks in self.model.parts.items():
            if group not in self.names:
                idx = self.insert("meshes", {"name": group, "primitives": []})
                node = {"name": group, "mesh": idx}
                if group.startswith(("Wreck", "Mend")) or group in HIDDEN:
                    node["scale"] = [0, 0, 0]
                self.names[group] = idx
                self.data["scenes"][0]["nodes"].append(self.insert("nodes", node))
            positions, faces, normals_, cols, tex = zip(*chunks)
            p, n, c, uv = [np.concatenate(x) for x in (positions, normals_, cols, tex)]
            indices = np.cumsum([0] + [len(v) for v in positions])
            f = np.concatenate([q + k for q, k in zip(faces, indices)])
            attrs = {
                "POSITION": self.array(gl_axis(p), bounds=True),
                "NORMAL": self.array(gl_axis(n)),
                "COLOR_0": self.array(c),
            }
            if MATERIALS[mat]["pattern"]:
                tangent = tangents(p, n, uv, f)
                attrs.update(
                    TEXCOORD_0=self.array(uv),
                    TANGENT=self.array(np.column_stack([gl_axis(tangent[:, :3]), tangent[:, 3]])),
                )
            self.data["meshes"][self.names[group]]["primitives"].append(
                {"attributes": attrs, "indices": self.array(f.ravel(), True), "material": self.material(mat)}
            )
        self.data["buffers"] = [{"byteLength": len(self.blob)}]
        for key in ("images", "textures"):
            if not self.data[key]:
                del self.data[key]
        data = json.dumps(self.data, separators=(",", ":")).encode()
        data += b" " * ((-len(data)) % 4)
        path = OUT / "Models" / (self.model.name + ".glb")
        path.write_bytes(
            struct.pack("<4sIII4s", b"glTF", 2, 28 + len(data) + len(self.blob), len(data), b"JSON")
            + data
            + struct.pack("<I4s", len(self.blob), b"BIN\0")
            + self.blob
        )
        print(path.name, len(self.data["meshes"]), path.stat().st_size, flush=True)
