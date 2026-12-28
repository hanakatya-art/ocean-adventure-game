import * as T from "three";
import { environment } from "./sea.js";
import { effects } from "./effects.js";

export function applyPose(obj, p) {
  obj.visible = p[6] > 0;
  if (!obj.visible) return;
  obj.position.set(p[0], p[2], -p[1]);
  obj.rotation.set(p[5], p[3], p[4], "YZX");
  obj.scale.set(p[6], p[8], p[7]);
}
function skins(ship) {
  const parts = Array.from({ length: 10 }, (_, i) => [
    ship.getObjectByName("Skin" + i),
    ship.getObjectByName("Wreck" + i),
  ]);
  for (const [, broken] of parts) broken.scale.setScalar(1);
  return (holes) => {
    parts.forEach(([good, broken], i) => {
      broken.visible = Boolean(holes & (1 << i));
      good.visible = !broken.visible;
    });
  };
}
export function world(canvas, assets, s0) {
  const renderer = new T.WebGLRenderer({
    canvas,
    antialias: true,
    powerPreference: "high-performance",
    alpha: false,
  });
  renderer.shadowMap.enabled = true;
  renderer.shadowMap.type = T.PCFShadowMap;
  renderer.toneMapping = T.ACESFilmicToneMapping;
  renderer.setClearColor(0, 0);
  renderer.debug.onShaderError = (gl, program, v, f) => {
    throw new Error(
      "Shader " +
        gl.getProgramInfoLog(program) +
        " " +
        gl.getShaderInfoLog(v) +
        " " +
        gl.getShaderInfoLog(f),
    );
  };
  const scene = new T.Scene(),
    camera = new T.PerspectiveCamera(48, 1, 0.052, 4200);
  const { Windward: boat, Corsair: enemy, Bori: hero, Reefs } = assets.models;
  const limbs = new Set(assets.game.names.slice(0, s0.limbCount));
  for (const part of [...assets.models.Equipment.children])
    (limbs.has(part.name) ? hero : boat).add(part);
  boat.add(hero);
  const group = new T.Group();
  group.add(Reefs);
  for (const [name, [x, y]] of Object.entries(SEA_DATA.layout)) {
    const island = assets.models[name];
    island.position.set(x, 0, -y);
    group.add(island);
  }
  scene.add(group, boat, enemy);
  const dress = skins(boat),
    pirate = skins(enemy);
  const parts = assets.game.names.map((name, i) => {
    const root =
      i < s0.limbCount ? hero : i < s0.limbCount + s0.gearCount ? boat : enemy;
    const q = root.getObjectByName(name);
    if (!q) throw new Error("없는 부품 " + name);
    return q;
  });
  const materials = new Map();
  for (const ship of [boat, enemy])
    ship.traverse((q) => {
      if (!q.isMesh) return;
      const m = q.material;
      if (
        !["Deck", "Oak", "Paint", "Bronze", "Glass"].includes(m.name) ||
        materials.has(m)
      )
        return;
      materials.set(m, {
        roughness: m.roughness,
        emissive: m.emissiveIntensity,
      });
    });
  const sea = environment(scene, assets, renderer);
  const fx = effects(scene);
  const direction = new T.Vector3();
  let previousQ = -1;
  const update = (s, opt) => {
    const w = canvas.clientWidth || innerWidth,
      h = canvas.clientHeight || innerHeight;
    for (let i = 0; i < parts.length; i++) applyPose(parts[i], s.parts[i]);
    applyPose(boat, s.ship);
    applyPose(enemy, s.enemy);
    applyPose(hero, s.body);
    applyPose(group, s.group);
    hero.visible = !(s.scoped && opt.mode === 0) && s.sink < 0.9;
    enemy.visible =
      s.enemySink < 1 &&
      Math.hypot(s.eye[0] - s.enemy[0], s.eye[1] - s.enemy[1]) < 1800;
    dress(s.holes);
    pirate(s.enemyHoles);
    if (
      renderer.getPixelRatio() !== pixelRatio(opt.quality) ||
      renderer.domElement.width !== Math.floor(w * renderer.getPixelRatio()) ||
      renderer.domElement.height !== Math.floor(h * renderer.getPixelRatio())
    ) {
      renderer.setPixelRatio(pixelRatio(opt.quality));
      renderer.setSize(w, h, false);
    }
    if (previousQ !== opt.quality) {
      renderer.shadowMap.enabled = opt.quality > 0;
      previousQ = opt.quality;
    }
    camera.aspect = w / h;
    camera.fov =
      (2 *
        Math.atan(
          Math.tan((s.fov * Math.PI) / 360) *
            Math.max(1, s.minAspect / camera.aspect),
        ) *
        180) /
      Math.PI;
    camera.near = Math.max(0.044, Math.min(1, s.eye[2] * 0.0009));
    camera.position.set(s.eye[0], s.eye[2], -s.eye[1]);
    camera.lookAt(s.focus[0], s.focus[2], -s.focus[1]);
    camera.updateProjectionMatrix();
    camera.updateMatrixWorld();
    const { day } = sea.update(s, camera, opt.climate, opt.minutes);
    for (const [m, base] of materials) {
      m.roughness = base.roughness * (1 - opt.climate.rain * 0.43);
      if (m.name === "Glass") m.emissiveIntensity = 0.48 + 6 * (1 - day);
    }
    fx(s, opt.climate);
    renderer.shadowMap.autoUpdate = false;
    renderer.shadowMap.needsUpdate = true;
    sea.reflect(camera, opt.quality);
    renderer.render(scene, camera);
  };
  function forward() {
    camera.getWorldDirection(direction);
    return [direction.x, -direction.z, direction.y];
  }
  function project(pos, local = false, lift = 0) {
    direction.set(pos[0], pos[2] + lift, -pos[1]);
    if (local) direction.applyMatrix4(boat.matrixWorld);
    direction.project(camera);
    if (
      direction.z > 1 ||
      direction.z < 0 ||
      Math.abs(direction.x) > 1 ||
      Math.abs(direction.y) > 1
    )
      return null;
    return [
      (direction.x * 0.5 + 0.5) * canvas.clientWidth,
      (0.5 - 0.5 * direction.y) * canvas.clientHeight,
    ];
  }
  return { update, forward, project };
}
function pixelRatio(q) {
  return Math.min(window.devicePixelRatio || 1, [0.78, 1.1, 1.72][q]);
}
