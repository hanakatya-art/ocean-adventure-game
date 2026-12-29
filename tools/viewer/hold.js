import * as T from "three";
import surface from "./bilge.vert.glsl";
import water from "./bilge.frag.glsl";

function pool(mesh, ripples) {
  const mirror = new T.WebGLRenderTarget(350, 220);
  const camera = new T.PerspectiveCamera(),
    plane = new T.Plane();
  const point = new T.Vector3(),
    normal = new T.Vector3();
  const uniforms = {
    reflection: { value: mirror.texture },
    reflectMatrix: { value: new T.Matrix4() },
    clock: { value: 0 },
    depth: { value: 0 },
    swell: { value: 1 },
    mirrorStrength: { value: 0 },
    ripples: { value: ripples },
    splashes: { value: Array.from({ length: 10 }, () => new T.Vector3()) },
    stepAt: { value: new T.Vector2() },
    movement: { value: 0 },
  };
  mesh.castShadow = false;
  mesh.material = new T.ShaderMaterial({
    vertexShader: surface,
    fragmentShader: water,
    uniforms,
    transparent: true,
    side: T.DoubleSide,
    depthWrite: false,
  });
  mesh.renderOrder = 2;
  function reflect(renderer, scene, eye, focus, quality) {
    uniforms.mirrorStrength.value = 0;
    if (!mesh.visible || !quality) return;
    normal.set(0, 1, 0).transformDirection(mesh.matrixWorld);
    point.setFromMatrixPosition(mesh.matrixWorld);
    plane.setFromNormalAndCoplanarPoint(normal, point);
    const distance = plane.distanceToPoint(eye.position);
    if (distance < 0.04) return;
    camera.copy(eye);
    camera.position.addScaledVector(normal, -2 * distance);
    camera.up.setFromMatrixColumn(eye.matrixWorld, 1).reflect(normal).negate();
    camera.lookAt(
      point
        .copy(focus)
        .addScaledVector(normal, -2 * plane.distanceToPoint(focus)),
    );
    camera.updateMatrixWorld();
    uniforms.reflectMatrix.value.multiplyMatrices(
      camera.projectionMatrix,
      camera.matrixWorldInverse,
    );
    plane.constant -= 0.015;
    mesh.visible = false;
    renderer.clippingPlanes = [plane];
    renderer.setRenderTarget(mirror);
    renderer.render(scene, camera);
    renderer.clippingPlanes = [];
    renderer.setRenderTarget(null);
    mesh.visible = true;
    uniforms.mirrorStrength.value = 1;
  }
  return { reflect, uniforms };
}

function leaks(root, splashes) {
  const nodes = splashes.map((_, i) => root.getObjectByName("Breach" + i));
  const drops = new T.InstancedMesh(
    new T.IcosahedronGeometry(1, 0),
    new T.MeshStandardMaterial({
      color: 0xa4e5ef,
      emissive: 0x1d5264,
      roughness: 0.15,
      transparent: true,
      opacity: 0.82,
    }),
    10 * 104,
  );
  drops.frustumCulled = false;
  drops.renderOrder = 3;
  root.add(drops);
  const tmp = new T.Object3D();
  function bead(x, y, z, r, stretch, yaw, tilt = 0) {
    tmp.position.set(x, z, -y);
    tmp.rotation.set(0, yaw, tilt, "YZX");
    tmp.scale.set(r * stretch, r, r);
    tmp.updateMatrix();
    drops.setMatrixAt(drops.count++, tmp.matrix);
  }
  return (s) => {
    drops.count = 0;
    const wave = s.parts[s.floodNode];
    for (let i = 0; i < 10; i++) {
      const jet = s.parts[s.leakNode + i];
      const splash = splashes[i];
      splash.z = 0;
      if (!nodes[i].visible || s.leaks[i] === 0) continue;
      const [x, y, z, yaw] = jet;
      const dx = -Math.cos(yaw),
        dy = -Math.sin(yaw);
      const lift = 0.055 + 0.024 * Math.sin(s.time * 11);
      const h0 = Math.max(-0.71, wave[2] + x * wave[4] + y * wave[5]);
      const fall = Math.max(0, z + lift - h0);
      // A pressure-driven arc plunges into the water. A submerged opening
      // boils at the surface rather than drawing a jet through the sailor.
      const speed = Math.min(3.3, 0.95 + 104 * s.leaks[i]);
      const time = (0.31 + Math.sqrt(0.096 + 19.62 * fall)) / 9.81;
      const radius =
        Math.min(1.45, speed * time) * T.MathUtils.smoothstep(fall, 0, 0.16);
      const a = x + dx * radius,
        b = y + dy * radius;
      const h = Math.max(-0.71, wave[2] + a * wave[4] + b * wave[5]);
      splash.set(a, b, Math.min(1.5, 0.36 + 65 * s.leaks[i]));
      for (let j = 0; j < 63 && fall > 0.04; j++) {
        const t = (s.time / time + j / 63) % 1;
        const k = 1 + 0.04 * Math.cos(j * 3.81);
        const line =
          ((j % 3) - 1) * 0.047 + 0.016 * Math.cos(15 * t + s.time * 9);
        const top =
          z + lift + line + 0.16 * t * (1 - t) + (h - z - lift) * t * t;
        const side =
          Math.sin(12.57 * t + s.time * 5 + j * 2.3) * (0.026 + 0.03 * t);
        bead(
          x + dx * radius * t * k - dy * side,
          y + dy * radius * t * k + dx * side,
          top,
          0.022 + 0.042 * (1 - t * t),
          2.1,
          yaw,
          Math.atan2(2 * (z + lift - h) * t, radius),
        );
      }
      for (let j = 0; j < 40; j++) {
        const t = (s.time * 2.22 + j * 0.719) % 1,
          theta = j * 2.39;
        const r = t * (0.22 + 0.22 * (1 + Math.sin(j)));
        bead(
          a + r * Math.cos(theta),
          b + r * Math.sin(theta),
          h + 0.025 + (1 + 0.63 * Math.sin(j * 16.7)) * t * (1 - t),
          0.009 + 0.021 * (1 - t),
          1.43,
          theta,
        );
      }
    }
    drops.visible = drops.count > 0;
    drops.instanceMatrix.needsUpdate = true;
  };
}

function lanterns(root) {
  const canvas = document.createElement("canvas");
  canvas.width = canvas.height = 96;
  const ctx = canvas.getContext("2d"),
    aura = ctx.createRadialGradient(48, 48, 0, 48, 48, 48);
  for (const [stop, alpha] of [
    [0, 1],
    [0.17, 0.44],
    [0.42, 0.118],
    [1, 0],
  ])
    aura.addColorStop(stop, "rgba(255,190,75," + alpha + ")");
  ctx.fillStyle = aura;
  ctx.fillRect(0, 0, 96, 96);
  const tex = new T.CanvasTexture(canvas);
  const lights = [
    [-6.2, -1.08, 1.45],
    [-2.44, 1.16, 1.42],
    [2.36, 1.55, 1.43],
    [5.93, 1.05, 1.45],
  ].map(([x, y, z]) => {
    const light = new T.PointLight(0xffaf60, 6.8, 5, 1.78);
    light.position.set(x, z - 0.12, -y);
    const glow = new T.Sprite(
      new T.SpriteMaterial({
        map: tex,
        blending: T.AdditiveBlending,
        depthWrite: false,
        transparent: true,
      }),
    );
    glow.position.set(x, z, -y);
    glow.scale.setScalar(1.26);
    glow.renderOrder = 5;
    root.add(light, glow);
    return light;
  });
  const sun = new T.PointLight(0xbdebff, 9, 6.2, 1.67);
  sun.position.set(1.25, 2.06, 0);
  const spill = new T.PointLight(0x83d5ff, 4, 5.1, 1.45);
  spill.position.set(-3.46, 1.32, 2.59);
  root.add(sun, spill);
  const wick = root.getObjectByName("OilFlame");
  const port = root.getObjectByName("Seaglass");
  for (const o of [wick, port]) {
    o.castShadow = false;
    o.material = o.material.clone();
    o.material.emissive.set(o === wick ? 0xffa231 : 0x8fdaf2);
  }
  wick.material.emissiveIntensity = 2.4;
  return (time, day) => {
    lights.forEach(
      (l, i) =>
        (l.intensity =
          7.7 +
          0.22 * Math.sin(time * 7 + i) +
          0.16 * Math.sin(time * 9.8 + i * 5)),
    );
    sun.intensity = 1.05 + 8 * day;
    spill.intensity = 2 + 4.2 * day;
    port.material.emissiveIntensity = 0.16 + day * 1.48;
  };
}

export function lowerDeck(assets) {
  const root = assets.models.Hold;
  const surface = root.getObjectByName("BilgeWater");
  const cold = root.getObjectByName("Icebox");
  const seal = new T.PointLight(0x68e5dc, 0, 2.48, 1.76);
  seal.position.set(-7.23, 0.81, -0.57);
  root.add(seal);
  root.traverse((o) => {
    o.userData.inside = true;
  });
  const { reflect, uniforms: u } = pool(surface, assets.ripples);
  const drawLeaks = leaks(root, u.splashes.value);
  const light = lanterns(root);
  return {
    reflect,
    update(s, opt, day) {
      const active = s.inside && opt.mode === 0;
      root.visible = !!(active || (s.hatch && !s.lost));
      cold.visible = !!s.cooler;
      seal.intensity = s.cooler
        ? 1.78
        : s.chapter === 2
          ? 1.04 + 0.37 * Math.sin(s.time * 3.8)
          : 0;
      if (!root.visible) return;
      light(s.time, day * (1 - 0.58 * opt.climate.clouds));
      u.clock.value = s.time;
      u.depth.value = s.depth;
      u.swell.value = 0.85 + 0.27 * opt.climate.waves;
      u.stepAt.value.set(s.body[0], s.body[1]);
      u.movement.value = s.moving;
      drawLeaks(s);
    },
  };
}
