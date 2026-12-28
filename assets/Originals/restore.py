"""Recover the project's original 0.5 models and PBR maps without executing the game."""

import argparse
import base64
import gzip
import hashlib
import json
import re
import struct
import zipfile
from pathlib import Path

SOURCE = "421a511353e287756de55d542e30574f2ed4a63a695ca1d262a21a63ddb223cf"
MODELS = ("BellRock", "Crescent", "Needles", "Reefs", "Bori", "Windward", "Corsair")


def unpack(path):
    if hashlib.sha256(path.read_bytes()).hexdigest() != SOURCE:
        raise ValueError("이 프로젝트에서 보관한 Bori-Play-0.5.zip과 다른 파일입니다.")
    with zipfile.ZipFile(path) as archive:
        html = archive.read("OceanAdventure-0.5.html")
    data = {}
    for match in re.finditer(rb'<script type="application/octet-stream" id="(\w+)">([^<]+)</script>', html):
        name = match.group(1).decode("ascii")
        payload = base64.b64decode(match.group(2).strip(), validate=True)
        data[name] = gzip.decompress(payload) if payload.startswith(b"\x1f\x8b") else payload
    return data


def recover_model(model, data):
    # 0.5 deduplicated images in the HTML, leaving zeroed buffer views in each GLB.
    raw = bytearray(data[model])
    end = 20 + struct.unpack_from("<I", raw, 12)[0]
    doc = json.loads(raw[20:end])
    for image in doc.get("images", []):
        view = doc["bufferViews"][image["bufferView"]]
        bitmap = data["Map_" + image["name"]]
        start = end + 8 + view.get("byteOffset", 0)
        size = view["byteLength"]
        if len(bitmap) != size or raw[start : start + size] != bytes(size):
            raise ValueError(f"{model}: {image['name']} 이미지 위치 또는 크기를 확인하세요.")
        raw[start : start + size] = bitmap
    return raw


def recover(archive, output):
    data = unpack(archive)
    models = {model: recover_model(model, data) for model in MODELS}
    (output / "Maps").mkdir(exist_ok=True, parents=True)
    (output / "Models").mkdir(exist_ok=True, parents=True)
    for name, raw in data.items():
        if name.startswith("Map_") or name in ("Ripples", "Shelf"):
            filename = name.removeprefix("Map_") + ".png"
            (output / "Maps" / filename).write_bytes(raw)
    (output / "Hazards.bin").write_bytes(data["Chart"])
    for name, raw in models.items():
        (output / "Models" / (name + ".glb")).write_bytes(raw)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    recover(args.archive, args.output)
