import * as T from "three";
import { environment } from "./sea.js";
import { rigging } from "./rigging.js";
import { effects } from "./effects.js";

export function applyPose(obj, p) {
  obj.visible = p[6] > 0;
  if (!obj.visible) return;
  obj.position.set(p[0], p[2], -p[1]);
  obj.rotation.set(p[5], p[3], p[4], "YZX");
  obj.scale.set(p[6], p[8], p[7]);
}
function footShadow(boat) {
  const disc = new T.Mesh(
    new T.PlaneGeometry(1.03, 0.78),
    new T.ShaderMaterial({
      transparent: true,
      depthWrite: false,
      uniforms: { strength: { value: 0.68 } },
      vertexShader:
        "varying vec2 pos; void main(){pos=2.*uv-1.;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}",
      fragmentShader:
        "varying vec2 pos;uniform float strength;void main(){gl_FragColor=vec4(.07,.033,.02,strength*(1.-smoothstep(.15,1.,dot(pos,pos))));}",
    }),
  );
  disc.rotation.x = -Math.PI / 2;
  boat.add(disc);
  return (s) => {
    disc.visible =
      !s.lost &&
      !s.passage &&
      s.station !== 9 &&
      s.station !== 10 &&
      !s.scoped &&
      !s.firstPerson;
    const h = Math.max(0, s.body[2] - s.deck);
    disc.material.uniforms.strength.value = 0.68 / (1 + 2 * h);
    disc.position.set(s.body[0], s.deck + 0.018, -s.body[1]);
    disc.scale.setScalar(1 + 0.24 * h);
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
  renderer.shadowMap.type = T.PCFSoftShadowMap;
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
    camera = new T.PerspectiveCamera(48, 1, 0.1, 6200);
  const { Windward: boat, Corsair: enemy, Bori: hero, Reefs } = assets.models;
  const limbs = new Set(assets.game.names.slice(0, s0.limbCount));
  for (const name of ["Deckboards", "Fittings", "Rigging"])
    boat.getObjectByName(name).removeFromParent();
  for (const part of [
    ...assets.models.Equipment.children,
    ...assets.models.Refit.children,
    ...assets.models.Angler.children,
    ...assets.models.Rescue.children,
  ])
    (limbs.has(part.name) ? hero : boat).add(part);
  boat.add(hero, assets.models.Hold);
  const group = new T.Group();
  group.add(Reefs);
  for (const [name, [x, y]] of Object.entries(SEA_DATA.layout)) {
    const island = assets.models[name];
    island.position.set(x, 0, -y);
    group.add(island);
  }
  const gate = assets.models.TideGate;
  const bell = gate.getObjectByName("TideBell");
  const inlay = gate.getObjectByName("Inlay");
  const glass = inlay.material.clone();
  glass.name = "Seal";
  glass.emissive.set(0x28e9d6);
  inlay.material = glass;
  const pulse = new T.PointLight(0x76fff2, 0, 10);
  pulse.position.set(1.8, 6.5, 0);
  gate.add(pulse);
  scene.add(group, boat, enemy, gate);
  const dress = rigging(boat, assets.game.deform),
    pirate = rigging(enemy, assets.game.deform, true),
    shadow = footShadow(boat);
  const parts = assets.game.names.map((name, i) => {
    const root =
      i < s0.limbCount ? hero : i < s0.limbCount + s0.gearCount ? boat : enemy;
    const q = root.getObjectByName(name);
    if (!q) throw new Error("없는 부품 " + name);
    return q;
  });
  const fx = effects(scene);
  const render = environment(scene, assets, renderer, fx);
  const direction = new T.Vector3(),
    focus = new T.Vector3(),
    target = new T.Vector3(),
    desiredEye = new T.Vector3();
  let previousView = "",
    last = 0;
  let previousQ = -1;
  const update = (s, opt, renderDt) => {
    const w = canvas.clientWidth || innerWidth,
      h = canvas.clientHeight || innerHeight;
    for (let i = 0; i < parts.length; i++) applyPose(parts[i], s.parts[i]);
    applyPose(boat, s.ship);
    applyPose(enemy, s.enemy);
    applyPose(hero, s.body);
    applyPose(group, s.group);
    applyPose(gate, s.gate);
    applyPose(bell, s.bell);
    glass.emissiveIntensity = 0.44 + s.signal * 3.1;
    pulse.intensity = 1 + s.signal * 41;
    hero.visible =
      !(s.scoped && opt.crewView) &&
      !(s.firstPerson && opt.mode === 0) &&
      s.sink < 0.9;
    enemy.visible =
      s.enemySink < 1 &&
      Math.hypot(s.eye[0] - s.enemy[0], s.eye[1] - s.enemy[1]) < 1800;
    dress(s.holes, s.time, opt.quality, !s.inside || !opt.crewView);
    pirate(
      s.enemyHoles,
      s.time,
      opt.quality,
      enemy.visible && (!s.inside || !opt.crewView),
    );
    shadow(s);
    boat.updateMatrixWorld(true);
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
    const close = opt.crewView && !s.lost;
    const precise =
      close &&
      (s.firstPerson ||
        s.tool === 2 ||
        s.scoped ||
        s.inside ||
        s.station === 10);
    const ratio = Math.max(1, s.minAspect / camera.aspect);
    const tangent = Math.tan((s.fov * Math.PI) / 360) * ratio;
    const limit = Math.min(1.11, tangent);
    camera.fov = (360 / Math.PI) * Math.atan(limit);
    camera.near = s.firstPerson
      ? 0.038
      : s.inside && close
        ? 0.052
        : close
          ? 0.1
          : 0.15;
    target.set(s.focus[0], s.focus[2], -s.focus[1]);
    desiredEye.set(s.eye[0], s.eye[2], -s.eye[1]);
    if (!precise)
      desiredEye
        .sub(target)
        .multiplyScalar(tangent / limit)
        .add(target);
    const view = [opt.mode, s.lost, s.firstPerson, s.scoped, s.inside].join(
      "/",
    );
    const dt = Math.max(0, Math.min(0.5, s.time - last));
    const snap =
      view !== previousView ||
      precise ||
      s.time < last ||
      (opt.mode >= 3 && opt.mode <= 6);
    const weight = snap
      ? 1
      : 1 - Math.exp(-(renderDt ?? dt) * (close ? 17 : 10));
    camera.position.lerp(desiredEye, weight);
    if (!precise && !s.passage)
      camera.position.y = Math.max(1.75, camera.position.y);
    focus.lerp(target, weight);
    camera.lookAt(focus);
    camera.updateProjectionMatrix();
    camera.updateMatrixWorld();
    previousView = view;
    last = s.time;
    fx.update(s);
    render(s, opt, camera, focus, dt);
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
  // Marker positions follow the moving carriage, independent of barrel elevation.
  const carriages = Array.from({ length: 6 }, (_, i) =>
    boat.getObjectByName("Carriage" + i),
  );
  function stationPoint(s, i) {
    let [x, y, z] = s.stations[i];
    if (i < 3) return project([x + 0.67, y, z + 1.73], true);
    const angle = carriages[i - 3].rotation.y;
    const reach = i < 6 ? 0.95 : -0.95;
    return project(
      [x - reach * Math.sin(angle), y + reach * Math.cos(angle), z + 1.43],
      true,
    );
  }
  return { update, forward, stationPoint, project };
}
function pixelRatio(q) {
  return Math.min(
    window.devicePixelRatio || 1,
    [0.78, 1.1, 1.6][q],
    Math.sqrt(3400000 / Math.max(1, innerWidth * innerHeight)),
  );
}
