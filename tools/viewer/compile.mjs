import { spawnSync } from "node:child_process";
import { existsSync, mkdirSync, readFileSync } from "node:fs";
import { fileURLToPath } from "node:url";
import path from "node:path";
const cwd = fileURLToPath(new URL(".", import.meta.url));
export const root = path.resolve(cwd, "../..");
export const sea = path.resolve(root, "Content/FirstSea");
export function compile() {
  const cache = path.join(cwd, "node_modules/.cache/sea");
  mkdirSync(cache, { recursive: true });
  const out = path.join(cache, "firstsea.wasm");
  const local = path.join(
    root,
    process.platform === "win32"
      ? ".venv/Scripts/python.exe"
      : ".venv/bin/python",
  );
  const py = process.env.PYTHON || (existsSync(local) ? local : "python3");
  const task = spawnSync(
    py,
    [
      "-m",
      "ziglang",
      "c++",
      "-target",
      "wasm32-wasi",
      "-mexec-model=reactor",
      "-std=c++20",
      "-O3",
      "-g0",
      "-s",
      "-fno-exceptions",
      "-fno-rtti",
      "-Wl,-z,stack-size=262144",
      "-I../../Source/OceanAdventure",
      "bridge.cpp",
      "../../Source/OceanAdventure/Voyage.cpp",
      "../../Source/OceanAdventure/Sailing.cpp",
      "../../Source/OceanAdventure/Hold.cpp",
      "../../Source/OceanAdventure/CrewMotion.cpp",
      "../../Source/OceanAdventure/Expedition.cpp",
      "../../Source/OceanAdventure/DeckRig.cpp",
      "-o",
      out,
    ],
    {
      cwd,
      stdio: "inherit",
      env: { ...process.env, ZIG_LOCAL_CACHE_DIR: cache },
    },
  );
  if (task.error) throw task.error;
  if (task.status !== 0) throw new Error("WebAssembly build failed");
  const data = readFileSync(out);
  const imports = WebAssembly.Module.imports(new WebAssembly.Module(data));
  if (imports.length)
    throw new Error("Unexpected dependencies " + JSON.stringify(imports));
  return data;
}
