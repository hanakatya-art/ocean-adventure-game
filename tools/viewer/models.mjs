import { createHash } from "node:crypto";
import { restoreMaps } from "./restore.js";

// Names are local to a glTF and may even be absent. Only the exact image bytes
// identify a shared texture. Keep per-material sampler and transform state.
export function splitMaps(raw, bank) {
  const body = Buffer.from(raw);
  const end = 20 + raw.readUint32LE(12);
  const meta = JSON.parse(raw.subarray(20, end));
  const placements = [];
  const byView = new Map();
  const images = (meta.images ?? []).map(({ bufferView }) => {
    if (bufferView == null) return null;
    if (byView.has(bufferView)) return byView.get(bufferView);
    const {
      byteLength: size,
      byteOffset = 0,
      buffer,
    } = meta.bufferViews[bufferView];
    const offset = end + 8 + byteOffset;
    if (
      buffer !== 0 ||
      size < 1 ||
      byteOffset < 0 ||
      offset + size > raw.length
    )
      throw new Error("Invalid embedded image");
    const image = raw.subarray(offset, offset + size);
    const key = "img-" + createHash("sha256").update(image).digest("hex");
    if (bank.has(key) && !bank.get(key).equals(image))
      throw new Error("Image collision");
    if (!bank.has(key)) bank.set(key, Buffer.from(image));
    byView.set(bufferView, key);
    placements.push([key, offset, size]);
    body.fill(0, offset, offset + size);
    return key;
  });
  // Do not let a lossy packing change reach a release.
  const restored = restoreMaps(Buffer.from(body), placements, (key) =>
    bank.get(key),
  );
  if (!restored.equals(raw)) throw new Error("Model changed during packaging");
  return { body, entry: { placements, images } };
}
