import { splitMaps } from "./models.mjs";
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
const index = {},
  bank = new Map();
for (const f of readdirSync(path.join(sea, "Models"))
  .filter((n) => n.endsWith(".glb"))
  .sort()) {
  const bytes = content("Models/" + f),
    name = path.parse(f).name;
  const { body, entry } = splitMaps(bytes, bank);
  index[name] = entry;
  pack(name, body);
}
for (const [id, image] of bank) pack(id, image, false);
for (const name of ["Ripples", "Shelf"])
  pack(name, content("Maps/" + name + ".png"), false);
pack("hazards", content("Hazards.bin"));
pack("wasm", compile());
const config = {
  index,
  surfaces: JSON.parse(content("Surfaces.json")),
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
