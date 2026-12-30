// Named scalar state followed by bulk pose and particle arrays. The C++ module
// owns all gameplay and advances in fixed steps even on slow displays.
export async function voyage(bytes, hazards) {
  const {
    instance: { exports: lib },
  } = await WebAssembly.instantiate(bytes);
  lib._initialize();
  const memory = lib.memory.buffer,
    view = new Uint8Array(memory),
    decoder = new TextDecoder();
  if (hazards.byteLength !== 1024 * 1024 * 2)
    throw new Error("해역 데이터가 손상되었습니다.");
  view.set(hazards, lib.chartPtr());
  lib.start();
  const addr = lib.atlas(),
    [limit, sector] = new Float32Array(memory, addr, 2),
    width = Math.round((2 * limit) / sector);
  const atlas = { limit, sector, width, islands: [] };
  for (let i = 0; i < width * width; i++)
    atlas.islands.push(
      Array.from(new Float32Array(memory, addr + 8 + i * 16, 4)),
    );
  const coords = new Float32Array(memory, lib.clothPtr(), lib.clothSize());
  // Process one mesh section at a time in the same coordinates as its GLB.
  function deform(yard, rest, target) {
    for (let i = 0; i < rest.length; i += coords.length) {
      const input = rest.subarray(i, i + coords.length);
      coords.set(input);
      lib.deform(yard, input.length);
      target.set(coords.subarray(0, input.length), i);
    }
  }
  const list = (fn) => {
    const names = [];
    for (let i = 0; ; i++) {
      const p = fn(i);
      if (p === 0) return names;
      names.push(decoder.decode(view.subarray(p, view.indexOf(0, p))));
    }
  };
  lib.frame(0, 0, 0, 1);
  const labels = list(lib.label),
    names = list(lib.part),
    offset = lib.buffer(),
    data = new Float32Array(memory, offset, 8192);
  if (new Set(labels).size !== labels.length)
    throw new Error("항해 데이터에 중복된 항목이 있습니다.");
  let j = 0;
  const take = (n) => {
    const start = j;
    j += n;
    return data.subarray(start, j);
  };
  const many = (count, n) => Array.from({ length: count }, () => take(n));
  const read = (camera) => {
    const end = lib.frame(camera.mode, camera.pan, camera.tilt, camera.zoom);
    j = 0;
    const s = {};
    for (const name of labels) s[name] = data[j++];
    for (const key of ["ship", "enemy", "body", "group", "gate", "bell"])
      s[key] = take(9);
    s.origin = take(3);
    s.current = take(3);
    s.leaks = take(10);
    s.parts = many(s.limbCount + s.gearCount + s.raiderCount, 9);
    for (const key of ["eye", "focus", "muzzle", "enemyMuzzle"])
      s[key] = take(3);
    s.stations = many(s.stationCount, 3);
    s.dots = many(s.dotCount, 3);
    s.shots = many(data[j++], 7);
    s.pieces = many(data[j++], 8);
    if (j !== end || names.length !== s.parts.length)
      throw new Error("동작 데이터가 맞지 않습니다.");
    return s;
  };
  function step(dt, held, taps, goal, forward, eye, weather, camera) {
    lib.advance(
      dt,
      held,
      taps,
      goal,
      ...forward,
      ...eye,
      weather.waves,
      weather.wind,
      weather.cyclone,
      weather.current,
    );
    return read(camera);
  }
  return {
    atlas,
    names,
    step,
    read,
    deform,
    reset: lib.start,
    restoreLog: lib.restoreLog,
  };
}
