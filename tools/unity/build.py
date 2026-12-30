"""Stage the same FirstSea sources as a desktop Unity project. No Editor needed."""

import json
import platform
import shutil
import struct
import subprocess
import sys
from argparse import ArgumentParser
from hashlib import sha256
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[2]
SEA = ROOT / "Content/FirstSea"
ASSETS = ROOT / "Unity/Assets"
SRC = ROOT / "Source/OceanAdventure"
SOURCES = [ROOT / "tools/viewer/bridge.cpp"] + [
    SRC / f"{name}.cpp"
    for name in ("Voyage", "Sailing", "Hold", "CrewMotion", "Expedition", "DeckRig")
]
PLATFORMS = {
    "linux": ("x86_64-linux-gnu", "libBoriSea.so", "Linux", "Linux64"),
    "windows": ("x86_64-windows-gnu", "BoriSea.dll", "Windows", "Win64"),
}


def dump_model(write, integer, string, file):
    """Flatten just the tightly packed, non-sparse GLB subset used by FirstSea."""
    data = file.read_bytes()
    magic, version, size, length, json_type = struct.unpack_from("<4sIII4s", data)
    if (magic, version, size, json_type) != (b"glTF", 2, len(data), b"JSON"):
        raise ValueError(file)
    model = json.loads(data[20 : 20 + length])
    buf = memoryview(data)[28 + length :]
    if struct.unpack_from("<I4s", data, 20 + length) != (len(buf), b"BIN\0"):
        raise ValueError(f"Unexpected GLB buffer in {file}")

    def channel(index, dim, count):
        entry = model["accessors"][index]
        view = model["bufferViews"][entry["bufferView"]]
        start = view.get("byteOffset", 0)
        end = start + view["byteLength"]
        if (
            entry["type"] != ("SCALAR" if dim == 1 else f"VEC{dim}")
            or entry["componentType"] != (5125 if dim == 1 else 5126)
            or entry["count"] != count
            or entry.get("byteOffset", 0)
            or "sparse" in entry
            or "byteStride" in view
            or view["buffer"] != 0
            or end > len(buf)
            or end - start != count * dim * 4
        ):
            raise ValueError(f"Unsupported accessor in {file} / {index}")
        write(buf[start:end])

    string(file.stem)
    nodes = model["nodes"]
    integer(len(nodes))
    for node in nodes:
        if node.keys() - {"name", "mesh", "scale"} or node.get(
            "scale", [1] * 3
        ) not in ([0] * 3, [1] * 3):
            raise ValueError(f"Unexpected transform: {node}")
        string(node["name"])
        integer(int(node.get("scale", [1])[0]))
        primitives = model["meshes"][node["mesh"]]["primitives"]
        integer(len(primitives))
        for p in primitives:
            attr = p["attributes"]
            if p.get("mode", 4) != 4:
                raise ValueError("Expected a triangle list")
            string(model["materials"][p["material"]]["name"])
            count = model["accessors"][attr["POSITION"]]["count"]
            indices = model["accessors"][p["indices"]]["count"]
            integer(count)
            integer(indices)
            flags = int("TEXCOORD_0" in attr) + 2 * int("TANGENT" in attr)
            integer(flags)
            for name, dim in (
                ("POSITION", 3),
                ("NORMAL", 3),
                ("COLOR_0", 3),
                ("TEXCOORD_0", 2),
                ("TANGENT", 4),
            ):
                if name in attr:
                    channel(attr[name], dim, count)
            channel(p["indices"], 1, indices)


def stage_sea(target):
    load = lambda name: json.loads((SEA / name).read_text(encoding="utf-8"))
    with target.open("wb") as stream:

        def integer(n):
            stream.write(struct.pack("<i", n))

        def binary(data):
            integer(len(data))
            stream.write(data)

        def string(text):
            binary(text.encode("utf-8"))

        def floats(values):
            stream.write(struct.pack(f"<{len(values)}f", *values))

        stream.write(b"BORISEA\x09")
        binary((SEA / "Hazards.bin").read_bytes())
        for name in ("Clear", "Storm", "Snow", "Typhoon"):
            info = load("Weather.json")[name]
            floats(
                [
                    info[k]
                    for k in (
                        "waves",
                        "clouds",
                        "rain",
                        "snow",
                        "cyclone",
                        "wind",
                        "current",
                        "fog",
                    )
                ]
            )
        layout = load("Layout.json")
        integer(len(layout))
        for name, point in layout.items():
            string(name)
            floats(point)
        maps = sorted((SEA / "Maps").glob("*.png"))
        integer(len(maps))
        for path in maps:
            string(path.stem)
            binary(path.read_bytes())
        mats = load("Surfaces.json")
        integer(len(mats))
        for name, info in mats.items():
            string(name)
            string(info["pattern"])
            floats(
                [info[k] for k in ("roughness", "metallic", "rain", "tidal", "coat")]
            )
            integer(int(info["twoSided"]))
        files = sorted((SEA / "Models").glob("*.glb"))
        integer(len(files))
        for file in files:
            dump_model(stream.write, integer, string, file)
    # Reuse the very same harmonics as the hull physics.
    waves = SEA / "Shaders/Swells.ush"
    (ASSETS / "Resources/Swells.cginc").write_bytes(waves.read_bytes())


def plugin_meta(name, os_name, platform_name):
    guid = sha256(("BoriSea/" + name).encode()).hexdigest()[:32]
    return f"""fileFormatVersion: 2
guid: {guid}
PluginImporter:
  externalObjects: {{}}
  serializedVersion: 2
  iconMap: {{}}
  executionOrder: {{}}
  defineConstraints: []
  isPreloaded: 0
  isOverridable: 0
  isExplicitlyReferenced: 0
  validateReferences: 1
  platformData:
  - first:
      Any:
    second:
      enabled: 0
      settings: {{}}
  - first:
      Editor: Editor
    second:
      enabled: 1
      settings:
        CPU: x86_64
        OS: {os_name}
        DefaultValueInitialized: true
  - first:
      Standalone: {platform_name}
    second:
      enabled: 1
      settings:
        CPU: x86_64
  userData:
  assetBundleName:
  assetBundleVariant:
"""


def stage_native(folder, target):
    triple, name, os_name, platform_name = PLATFORMS[target]
    binary = folder / name
    if (
        target == "linux"
        and platform.system() == "Linux"
        and platform.machine() == "x86_64"
        and shutil.which("g++")
    ):
        cmd = ["g++", "-fPIC", "-fvisibility=hidden", "-Wl,--no-undefined"]
    else:
        cmd = [sys.executable, "-m", "ziglang", "c++", "-target", triple]
    subprocess.run(
        [
            *cmd,
            "-std=c++20",
            "-O2",
            "-g0",
            "-fno-exceptions",
            "-fno-rtti",
            "-shared",
            "-s",
            "-I",
            str(SRC),
            *(str(s) for s in SOURCES),
            "-o",
            str(binary),
        ],
        cwd=folder,
        check=True,
    )
    (folder / (name + ".meta")).write_text(
        plugin_meta(name, os_name, platform_name), encoding="utf-8"
    )
    return binary


def main():
    parser = ArgumentParser(description=__doc__)
    host = platform.system().lower()
    parser.add_argument(
        "--target",
        choices=[*PLATFORMS, "both", "data"],
        default=host if host in PLATFORMS else "data",
    )
    parser.add_argument("--native-only", action="store_true")
    args = parser.parse_args()
    targets = (
        PLATFORMS
        if args.target == "both"
        else []
        if args.target == "data"
        else [args.target]
    )
    with TemporaryDirectory(prefix="bori-build-") as tmp:
        work = Path(tmp)
        if not args.native_only:
            source = work / "FirstSea.bytes"
            stage_sea(source)
            destination = ASSETS / "StreamingAssets"
            destination.mkdir(exist_ok=True)
            shutil.copyfile(source, destination / source.name)
            print(f"{source.name} {source.stat().st_size:,} B", flush=True)
        for target in targets:
            source = stage_native(work, target)
            destination = ASSETS / "Plugins/x86_64"
            destination.mkdir(parents=True, exist_ok=True)
            for path in (source, source.with_name(source.name + ".meta")):
                shutil.copyfile(path, destination / path.name)
            print(f"{source.name} {source.stat().st_size:,} B", flush=True)


if __name__ == "__main__":
    main()
