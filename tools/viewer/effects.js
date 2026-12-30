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
  const root = new T.Group();
  scene.add(root);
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
    root.add(b);
    list.push(b);
    return b;
  }
  const box = new T.BoxGeometry();
  const dots = batch(sphere, new T.MeshBasicMaterial(), 48);
  const rounds = batch(
    sphere,
    new T.MeshStandardMaterial({
      color: 0x332727,
      roughness: 0.5,
      metalness: 0.58,
    }),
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
    sphere,
    new T.MeshBasicMaterial({
      color: 0xffb437,
      blending: T.AdditiveBlending,
      transparent: true,
      depthWrite: false,
    }),
    256 + 12 * 6,
  );
  const flash = [0, 1].map(() => {
    const l = new T.PointLight(0xff942a, 0, 8, 1.61);
    root.add(l);
    return l;
  });
  const marker = new T.Mesh(
    new T.TorusGeometry(0.58, 0.038, 6, 32),
    new T.MeshBasicMaterial(),
  );
  const burst = batch(
    sphere,
    new T.MeshBasicMaterial({
      color: 0xffc066,
      transparent: true,
      opacity: 0.33,
      depthWrite: false,
      blending: T.AdditiveBlending,
    }),
    2,
  );
  const toward = new T.Vector3();
  root.add(marker);
  const fluffy = mistSprite();
  const smoke = [];
  function update(s) {
    for (const obj of list) obj.count = 0;
    for (const f of smoke) f.visible = false;
    for (let i = 0; i < flash.length; i++) {
      const p = i ? s.enemyMuzzle : s.muzzle;
      flash[i].position.set(p[0], p[2], -p[1]);
      const strength = i ? s.enemyFlash : s.flash;
      const size = strength * (!i && s.tool === 2 ? 0.21 : 0.8);
      flash[i].intensity = strength ** 2 * 165;
      if (size > 0) emit(burst, p[0], p[1], p[2], size, size, size);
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
          chips.count % 2 ? 0xb47642 : 0xe2a863,
          a * 2,
        );
      if (type === 2) {
        // Fine drops near the swimmer instead of cannon-sized foam balls.
        const drop = size * (s.passage === 2 ? 0.29 : 1);
        emit(spray, x, y, z, drop, drop * 1.25, drop * 0.82, a);
      }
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
          root.add(sprite);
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
        emit(
          sparks,
          x,
          y,
          z,
          size * 0.68,
          size * 0.165,
          size * 0.205,
          a,
          0xffdc8f,
        );
    }
    for (const [x, y, z, vx, vy, vz, hostile] of s.shots) {
      emit(rounds, x, y, z, 0.147, 0.147, 0.147);
      for (let j = 1; j <= 6; j++)
        emit(
          sparks,
          x - vx * j * 0.009,
          y - vy * j * 0.009,
          z - vz * j * 0.009,
          0.049 / j,
          0.0475 / j,
          0.0475 / j,
          0,
          hostile ? 0xff4837 : 0xffdd6f,
        );
    }
    for (let i = 0; i < s.dots.length; i++) {
      const [x, y, z] = s.dots[i];
      const r = i === s.dots.length - 1 ? 0.173 : 0.036 + i * 0.004;
      emit(dots, x, y, z, r, r, r, 0, s.impact === 4 ? 0x43ffdb : 0xffebb8);
    }
    marker.visible = s.dots.length > 0 && !!s.impact;
    if (marker.visible) {
      const [x, y, z] = s.dots.at(-1);
      const onShip = s.impact === 4;
      marker.material.color.set(onShip ? 0xff6a3d : 0xffdb85);
      marker.position.set(x, z + 0.1, -y);
      if (onShip) {
        const [ax, ay, az] = s.dots[0];
        toward.set(ax, az, -ay).sub(marker.position).normalize();
        marker.position.addScaledVector(toward, 0.66);
        marker.lookAt(toward.add(marker.position));
      } else marker.rotation.set(-Math.PI / 2, 0, 0);
    }
    for (const b of list) {
      b.visible = b.count > 0;
      if (!b.visible) continue;
      b.instanceMatrix.needsUpdate = true;
      if (b.instanceColor) b.instanceColor.needsUpdate = true;
    }
  }
  return { root, update };
}
