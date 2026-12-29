export function rigging(ship, deform, enemy = false) {
  const nodes = Object.fromEntries(
    ship.children.map((node) => [node.name, node]),
  );
  for (let zone = 0; zone < 10; zone++)
    nodes["Wreck" + zone].scale.setScalar(1);
  const pieces = [];
  for (let yard = enemy ? 6 : 0; yard <= (enemy ? 6 : 5); yard++) {
    const node = yard < 5 ? nodes["Sail" + yard] : nodes.Pennants;
    node.traverse((part) => {
      if (!part.isMesh) return;
      const { position } = part.geometry.attributes;
      pieces.push({ yard, mesh: part, rest: position.array.slice() });
      part.frustumCulled = false;
    });
  }
  let previous = -1;
  return (holes, time, quality, visible) => {
    for (let i = 0; i < 10; i++) {
      const broken = (holes & (1 << i)) !== 0;
      nodes["Skin" + i].visible = !broken;
      nodes["Wreck" + i].visible = broken;
    }
    if (
      !visible ||
      (time >= previous &&
        time - previous < (quality ? 1 / 30 : 1 / 15) - 0.00001)
    )
      return;
    previous = time;
    for (const { yard, mesh, rest } of pieces) {
      const { position } = mesh.geometry.attributes;
      deform(yard, rest, position.array);
      position.needsUpdate = true;
      if (quality > 0 && mesh.material.name === "Canvas")
        mesh.geometry.computeVertexNormals();
    }
  };
}
