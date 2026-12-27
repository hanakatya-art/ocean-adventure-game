import { readdirSync, readFileSync } from "node:fs";
import path from "node:path";
import assert from "node:assert/strict";
import validator from "gltf-validator";
import { sea } from "./compile.mjs";

const folder = path.join(sea, "Models");
for (const file of readdirSync(folder).filter((name) =>
  name.endsWith(".glb"),
)) {
  const data = readFileSync(path.join(folder, file));
  const model = JSON.parse(data.subarray(20, 20 + data.readUInt32LE(12)));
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
