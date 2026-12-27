import * as T from "three";
import { GLTFLoader } from "three/addons/loaders/GLTFLoader.js";
import { voyage } from "./game.js";
const assets = new Map();
function raw(name) {
  if (!assets.has(name)) {
    const tag = document.getElementById("asset-" + name);
    if (!tag) throw new Error("누락된 파일 " + name);
    const b64 = tag.textContent.trim();
    const b = Uint8Array.fromBase64
      ? Uint8Array.fromBase64(b64)
      : fallback(b64);
    tag.remove();
    assets.set(name, b);
  }
  return assets.get(name);
}
function fallback(s) {
  const str = atob(s),
    a = new Uint8Array(str.length);
  for (let i = 0; i < a.length; i++) a[i] = str.charCodeAt(i);
  return a;
}
async function unpack(key) {
  const stream = new Blob([raw(key)])
    .stream()
    .pipeThrough(new DecompressionStream("gzip"));
  assets.delete(key);
  return new Uint8Array(await new Response(stream).arrayBuffer());
}
async function png(name) {
  const img = await createImageBitmap(
    new Blob([raw(name)], { type: "image/png" }),
    { colorSpaceConversion: "none" },
  );
  const texture = new T.Texture(img);
  texture.flipY = false;
  texture.needsUpdate = true;
  return texture;
}
export async function load(progress) {
  const [wasm, hazards, ripples, shelf] = await Promise.all([
    unpack("wasm"),
    unpack("hazards"),
    png("Ripples"),
    png("Shelf"),
  ]);
  const game = await voyage(wasm, hazards);
  const loader = new GLTFLoader(),
    models = {},
    maps = new Map(),
    keys = Object.keys(SEA_DATA.index);
  let count = 0;
  for (const name of keys) {
    const glb = await unpack(name);
    for (const [id, index] of SEA_DATA.index[name]) glb.set(raw(id), index);
    const { scene } = await loader.parseAsync(glb.buffer, "");
    scene.traverse((o) => {
      if (!o.isMesh) return;
      o.castShadow = o.receiveShadow = true;
      const m = o.material;
      for (const channel of [
        "map",
        "normalMap",
        "roughnessMap",
        "metalnessMap",
        "aoMap",
      ]) {
        const tex = m[channel];
        if (!tex) continue;
        const id = channel + "_" + tex.name;
        if (tex.name && maps.has(id)) m[channel] = maps.get(id);
        else maps.set(id, tex);
        m[channel].anisotropy = 4;
      }
      if (m.name === "Glass") {
        m.emissive.set(0x261408);
        m.emissiveIntensity = 0.32;
      }
    });
    models[name] = scene;
    progress(++count / keys.length);
  }
  assets.clear();
  return { models, game, hazards, ripples, shelf };
}
