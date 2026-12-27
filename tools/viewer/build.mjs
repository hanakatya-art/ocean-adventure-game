import { readFileSync, writeFileSync, readdirSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { gzipSync } from "node:zlib";
import { build } from "esbuild";
import { root, sea, compile } from "./compile.mjs";

const here = fileURLToPath(new URL(".", import.meta.url));
const file = (f) => readFileSync(path.join(here, f), "utf8");
const content = (f) => readFileSync(path.join(sea, f));
const blobs = new Map();
function pack(name, raw, zip = true) {
  const bytes = zip ? gzipSync(raw, { level: 6 }) : raw;
  const code = bytes.toString("base64");
  if (blobs.has(name) && blobs.get(name) !== code)
    throw new Error("Asset conflict: " + name);
  blobs.set(name, code);
}
const index = {};
for (const f of readdirSync(path.join(sea, "Models"))
  .filter((n) => n.endsWith(".glb"))
  .sort()) {
  const bytes = content("Models/" + f),
    name = path.parse(f).name;
  const jsonEnd = 20 + bytes.readUint32LE(12);
  const meta = JSON.parse(bytes.subarray(20, jsonEnd));
  // Keep the GLBs self-contained in the repository. Store shared maps only
  // once in the portable page and reinsert them before parsing each model.
  index[name] = (meta.images || []).map(({ name, bufferView }) => {
    const { byteLength, byteOffset = 0 } = meta.bufferViews[bufferView];
    const i = jsonEnd + 8 + byteOffset;
    const png = bytes.subarray(i, i + byteLength);
    if (!blobs.has(name)) pack(name, png, false);
    png.fill(0);
    return [name, i];
  });
  pack(name, bytes);
}
for (const name of ["Ripples", "Shelf"])
  pack(name, content("Maps/" + name + ".png"), false);
pack("hazards", content("Hazards.bin"));
pack("wasm", compile());
const config = {
  index,
  layout: JSON.parse(content("Layout.json")),
  weather: Object.values(JSON.parse(content("Weather.json"))),
  swells: content("Shaders/Swells.ush").toString().trim(),
};
const res = await build({
  absWorkingDir: here,
  entryPoints: ["main.js"],
  bundle: true,
  format: "iife",
  minify: true,
  write: false,
  target: "es2021",
  legalComments: "inline",
  loader: { ".glsl": "text" },
  define: { SEA_DATA: JSON.stringify(config) },
});
const body = [...blobs]
  .map(
    ([k, data]) =>
      '<script type="application/octet-stream" id="asset-' +
      k +
      '">' +
      data +
      "</script>",
  )
  .join("\n");
const fields = {
  style: file("ui.css"),
  assets: body,
  three: file("node_modules/three/LICENSE"),
  app: res.outputFiles[0].text.replace(/<\/script/gi, "<\\/script"),
};
const html = file("index.html").replace(
  /<!--(\w+)-->/g,
  (m, key) => fields[key] ?? m,
);
writeFileSync(path.join(root, "Preview.html"), html);
console.log(
  "Standalone Preview.html",
  Math.round(Buffer.byteLength(html) / 104857.6) / 10,
  "MiB",
);
