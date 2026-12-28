import { readdirSync, readFileSync } from "node:fs";
import path from "node:path";
import assert from "node:assert/strict";
import validator from "gltf-validator";
import { sea } from "./compile.mjs";
import { splitMaps } from "./models.mjs";
import { restoreMaps } from "./restore.js";
import { gzipSync, gunzipSync } from "node:zlib";
const bank = new Map();
let images = 0;

const folder = path.join(sea, "Models");
for (const file of readdirSync(folder).filter((name) =>
  name.endsWith(".glb"),
)) {
  const data = readFileSync(path.join(folder, file));
  const model = JSON.parse(data.subarray(20, 20 + data.readUInt32LE(12)));
  const { body, entry } = splitMaps(data, bank);
  const copy = gunzipSync(gzipSync(body));
  assert.ok(
    restoreMaps(copy, entry.placements, (id) => bank.get(id)).equals(data),
    file,
  );
  images += entry.images.length;
  if (entry.images.length > 1) {
    // Emulate an exporter that uses the same label for every image.
    const clone = Buffer.from(data);
    const metadata = JSON.parse(JSON.stringify(model));
    for (const map of metadata.images) delete map.name;
    const json = Buffer.from(JSON.stringify(metadata));
    if (json.length <= data.readUInt32LE(12)) {
      clone.fill(32, 20, 20 + data.readUInt32LE(12));
      json.copy(clone, 20);
      assert.deepEqual(splitMaps(clone, bank).entry.images, entry.images);
    }
  }
  const { issues, info } = await validator.validateBytes(new Uint8Array(data), {
    uri: file,
    maxIssues: 0,
  });
  console.log(
    file,
    model.nodes.length,
    "nodes",
    info.totalTriangleCount,
    "triangles",
    issues.numErrors,
    "errors",
    issues.numWarnings,
    "warnings",
  );
  assert.equal(
    new Set(model.nodes.map((n) => n.name)).size,
    model.nodes.length,
  );
  // Component loader in Unreal expects local, uncompressed glTF buffers.
  for (const m of model.meshes)
    for (const p of m.primitives) {
      assert.equal(model.accessors[p.indices].componentType, 5125);
      for (const key of ["POSITION", "NORMAL", "COLOR_0"])
        assert.equal(model.accessors[p.attributes[key]].componentType, 5126);
    }
  if (issues.numErrors || issues.numWarnings)
    console.log(issues.messages.filter((i) => i.severity < 2).slice(0, 8));
  assert.equal(issues.numErrors + issues.numWarnings, 0);
}
console.log(
  images,
  "embedded images,",
  bank.size,
  "unique. All models round-tripped byte for byte.",
);
