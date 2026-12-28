export function rigging(ship) {
  const nodes = Object.fromEntries(
    ship.children.map((node) => [node.name, node]),
  );
  const flag = nodes.Pennants;
  for (let zone = 0; zone < 10; zone++)
    nodes["Wreck" + zone].scale.setScalar(1);
  const { position: vertices, uv } = flag.geometry.attributes;
  const initial = vertices.array.slice();
  flag.frustumCulled = false;
  return function (time, wind, angle, holes) {
    for (let i = 0; i < 10; i++) {
      const broken = (holes & (1 << i)) !== 0;
      nodes["Skin" + i].visible = !broken;
      nodes["Wreck" + i].visible = broken;
    }
    // All three pennants share one mesh. Rotate each about its own mast.
    const cos = Math.cos(angle),
      sin = Math.sin(angle);
    for (let i = 0; i < vertices.count; i++) {
      const x = initial[3 * i],
        height = initial[3 * i + 1],
        z = initial[3 * i + 2];
      const mast = x < -4.5 ? -7.75 : x < 4 ? -1.08 : 5.56;
      const weight = uv.getX(i);
      const phase = 16 * weight - time * (5 + 0.21 * wind) + 1.8 * height;
      const flap = z + weight * (0.13 + 0.0038 * wind) * Math.sin(phase);
      vertices.setXYZ(
        i,
        mast + (x - mast) * cos + flap * sin,
        height + 0.09 * weight * Math.sin(phase + 0.88),
        flap * cos - (x - mast) * sin,
      );
    }
    vertices.needsUpdate = true;
  };
}
