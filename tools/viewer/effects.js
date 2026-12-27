import * as T from "three";

function mistSprite() {
  const canvas = document.createElement("canvas");
  canvas.width = canvas.height = 96;
  const ctx = canvas.getContext("2d");
  const gradient = ctx.createRadialGradient(48, 48, 2, 48, 48, 47.7);
  gradient.addColorStop(0, "#ffffff");
  gradient.addColorStop(0.47, "#ffffffa1");
  gradient.addColorStop(1, "#ffffff00");
  ctx.fillStyle = gradient;
  ctx.fillRect(0, 0, 96, 96);
  return new T.CanvasTexture(canvas);
}
export function effects(scene) {
  const tmp = new T.Object3D(),
    colour = new T.Color(),
    sphere = new T.SphereGeometry(1, 11, 7);
  const emit = (mesh, x, y, z, w, h, d, angle = 0, tint = null, pitch = 0) => {
    tmp.position.set(x, z, -y);
    tmp.scale.set(w, h, d);
    tmp.rotation.set(angle, pitch, angle * 0.7, "YXZ");
    tmp.updateMatrix();
    mesh.setMatrixAt(mesh.count, tmp.matrix);
    if (tint !== null) mesh.setColorAt(mesh.count, colour.set(tint));
    mesh.count++;
  };
  const list = [];
  function batch(shape, material, capacity = 256) {
    const b = new T.InstancedMesh(shape, material, capacity);
    b.frustumCulled = false;
    b.count = 0;
    b.instanceMatrix.setUsage(T.DynamicDrawUsage);
    scene.add(b);
    list.push(b);
    return b;
  }
  const box = new T.BoxGeometry();
  const dots = batch(sphere, new T.MeshBasicMaterial({ color: 0xffde8b }), 48);
  const rounds = batch(
    sphere,
    new T.MeshStandardMaterial({ color: 0x292324, roughness: 0.65 }),
    12,
  );
  const chips = batch(box, new T.MeshStandardMaterial({ roughness: 0.67 }));
  const spray = batch(
    sphere,
    new T.MeshBasicMaterial({
      color: 0xd6ebff,
      transparent: true,
      opacity: 0.68,
      depthWrite: false,
    }),
  );
  const sparks = batch(
    box,
    new T.MeshBasicMaterial({
      color: 0xffb437,
      blending: T.AdditiveBlending,
      transparent: true,
      depthWrite: false,
    }),
  );
  const snow = batch(
    new T.IcosahedronGeometry(1, 0),
    new T.MeshBasicMaterial({
      color: 0xffffff,
      transparent: true,
      opacity: 0.88,
      depthWrite: false,
    }),
    1050,
  );
  const rain = batch(
    box,
    new T.MeshBasicMaterial({
      color: 0xd6eaff,
      transparent: true,
      opacity: 0.31,
      depthWrite: false,
    }),
    1350,
  );
  const flash = [0, 1].map(() => {
    const l = new T.PointLight(0xff942a, 0, 8, 1.61);
    scene.add(l);
    return l;
  });
  const fluffy = mistSprite();
  const smoke = [];
  let seed = 163;
  const rand = () => {
    seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0;
    return seed / 4294967296;
  };
  const drops = Array.from({ length: 1350 }, () => [
    rand() * 42,
    rand() * 42,
    rand() * 29,
    rand(),
  ]);
  const wrap = (n, size) => n - size * (Math.floor(n / size) + 0.5);
  return function update(s, weather) {
    for (const obj of list) obj.count = 0;
    for (const f of smoke) f.visible = false;
    for (let i = 0; i < flash.length; i++) {
      const p = i ? s.enemyMuzzle : s.muzzle;
      flash[i].position.set(p[0], p[2], -p[1]);
      flash[i].intensity = (i ? s.enemyFlash : s.flash) * 64;
    }
    let id = 0;
    for (const [x, y, z, type, a, r, life, span] of s.pieces) {
      const remaining = life / span;
      const size = r * Math.min(1, 4 * remaining);
      if (type === 1)
        emit(
          chips,
          x,
          y,
          z,
          size,
          0.219 * size,
          0.36 * size,
          a,
          id % 2 ? 0xb47642 : 0xe2a863,
          a * 2,
        );
      if (type === 2) emit(spray, x, y, z, size, size * 1.25, size * 0.82, a);
      if (type === 3) {
        if (!smoke[id]) {
          const sprite = new T.Sprite(
            new T.SpriteMaterial({
              map: fluffy,
              color: 0xb3aca1,
              transparent: true,
              depthWrite: false,
            }),
          );
          scene.add(sprite);
          smoke.push(sprite);
        }
        const f = smoke[id++];
        f.position.set(x, z, -y);
        f.scale.setScalar((1.28 + 3.6 * (1 - remaining)) * r);
        f.material.opacity = 0.67 * remaining;
        f.material.rotation = a;
        f.visible = true;
      }
      if (type >= 4)
        emit(sparks, x, y, z, size * 1.36, size * 0.33, size * 0.41, a);
    }
    for (const [x, y, z, vx, vy, vz, hostile] of s.shots) {
      emit(rounds, x, y, z, 0.147, 0.147, 0.147);
      for (let j = 1; j <= 6; j++)
        emit(
          sparks,
          x - vx * j * 0.009,
          y - vy * j * 0.009,
          z - vz * j * 0.009,
          0.098 / j,
          0.095 / j,
          0.095 / j,
          0,
          hostile ? 0xff4837 : 0xffdd6f,
        );
    }
    for (let i = 0; i < s.dots.length; i++) {
      const [x, y, z] = s.dots[i];
      const r = i === s.dots.length - 1 ? 0.173 : 0.036 + i * 0.004;
      emit(dots, x, y, z, r, r, r, 0, s.impact === 4 ? 0x43ffdb : 0xffebb8);
    }
    const t = s.time,
      wind = weather.wind * 0.68;
    const dx = wind * Math.cos(s.windAngle),
      dy = wind * Math.sin(s.windAngle);
    for (
      let i = 0;
      i < Math.ceil(weather.rain * 1350 + weather.snow * 1040) &&
      i < drops.length;
      i++
    ) {
      const [a, b, c, k] = drops[i],
        snowing = weather.snow > 0.3;
      const dt = t * (snowing ? 0.31 : 1);
      const x =
        s.eye[0] + wrap(a + dt * dx + (snowing ? Math.sin(t + k * 10) : 0), 42);
      const y = s.eye[1] + wrap(b + dt * dy, 42);
      const z =
        s.eye[2] + wrap(c - (snowing ? 1.8 : 22) * t * (0.92 + 0.17 * k), 29);
      if (z < 0) continue;
      if (snowing) {
        const r = 0.012 + 0.033 * k;
        emit(snow, x, y, z, r, r, r);
      } else {
        tmp.position.set(x, z, -y);
        tmp.scale.set(0.009, 0.41 + 0.63 * k, 0.009);
        tmp.quaternion.setFromUnitVectors(
          up,
          fall.set(dx, -22, -dy).normalize(),
        );
        tmp.updateMatrix();
        rain.setMatrixAt(rain.count++, tmp.matrix);
      }
    }
    for (const b of list) {
      b.visible = b.count > 0;
      if (!b.visible) continue;
      b.instanceMatrix.needsUpdate = true;
      if (b.instanceColor) b.instanceColor.needsUpdate = true;
    }
  };
}
const up = new T.Vector3(0, 1, 0),
  fall = new T.Vector3();
