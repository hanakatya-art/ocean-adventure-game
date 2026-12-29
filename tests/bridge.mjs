import { readFileSync } from "node:fs";
import assert from "node:assert/strict";
import path from "node:path";
import { compile, sea } from "../tools/viewer/compile.mjs";
import { voyage } from "../tools/viewer/game.js";
const file = (f) => readFileSync(path.join(sea, f));
const game = await voyage(compile(), file("Hazards.bin"));
const clear = JSON.parse(file("Weather.json")).Clear;
const view = { mode: 0, pan: 0, tilt: 0, zoom: 1 };
const tick = (dt, held = 0, press = 0, goal = -1) =>
  game.step(dt, held, press, goal, [0, 1, 0], [0, 0, 0], clear, view);
let s = game.read(view);
assert.equal(game.atlas.limit, 50000);
assert.equal(game.atlas.islands.length, 625);
function modelNodes(name) {
  const b = file("Models/" + name + ".glb");
  const glb = JSON.parse(b.subarray(20, 20 + b.readUInt32LE(12)));
  return glb.nodes.map((node) => node.name);
}
const props = new Set([
  ...modelNodes("Equipment"),
  ...modelNodes("Refit"),
  ...modelNodes("Hold"),
]);
for (const name of [
  "Stays",
  "WeatherDeck",
  "DeckGear",
  "Hold",
  "OilFlame",
  "Seaglass",
  "Stores",
  "Icebox",
])
  assert(props.delete(name));
let i = 0;
for (const [name, n] of [
  ["Bori", s.limbCount],
  ["Windward", s.gearCount],
  ["Corsair", s.raiderCount],
]) {
  const names = new Set(modelNodes(name));
  for (const part of game.names.slice(i, i + n))
    assert(
      names.has(part) || (name !== "Corsair" && props.delete(part)),
      name + "/" + part,
    );
  if (name !== "Bori")
    for (let j = 0; j < 10; j++)
      assert(names.has("Skin" + j) && names.has("Wreck" + j));
  i += n;
}
assert.equal(props.size, 0, "unbound equipment");
assert.equal(tick(0.25, 129, 1).sprint > 0, true);
s = tick(0.4, 0, 16);
assert.equal(s.airborne, 1);
assert(s.body[2] > 2.85);
tick(0.5);
assert.equal(tick(0.1, 0, 1024 | 8192).swings, 1);
assert.equal(tick(0.1, 0, 2048 | 8192).pistolShots, 1);
assert(tick(0.1, 0, 4096).fov < 12);
for (let i = 0; i < 3; i++) s = tick(0.5, 512);
assert.equal(s.tool, 0);
assert.equal(s.hp, 100);
s = tick(0.2, 0, 0, 4);
for (let i = 0; i < 10 && s.station < 0; i++) s = tick(0.25);
assert.equal(s.station, 4);
assert.equal(s.impact, 4);
s = tick(0.05, 0, 16);
assert.equal(s.shots.length, 1);
for (let i = 0; i < 15 && !s.wounds; i++) s = tick(0.5);
assert.equal(s.enemyHp, 64);
assert.equal(s.hp, 76);
s = tick(0.1, 0, 64);
for (let i = 0; i < 36 && s.wounds; i++) s = tick(0.25);
assert.equal(s.hp, 99);
assert.equal(s.hammerHits, 3);
assert.equal(s.wounds, 0);
assert(s.patches);
console.log("WebAssembly, atlas, animated nodes, crew, combat, repairs OK");
// Recreate the player's shortcut path from the deck, including a real return shot.
s = tick(0.1, 0, 0, 10);
for (let step = 0; step < 20 && !s.below; ++step) s = tick(0.4);
assert.equal(s.inside, 1);
assert(s.deck < 0 && s.hatch === 1);
assert(s.flood > 0 && s.depth > 0);
for (let i = 0; i < 20 && s.ingress === 0; i++) s = tick(0.25);
assert(s.ingress > 0);
for (let i = 0; i < 8; i++) s = tick(0.25);
const lastFlood = s.flood;
s = tick(0.25, 0, 0, 11);
for (let i = 0; i < 20 && !s.strokes; ++i) s = tick(0.25);
assert(s.strokes > 0 && s.flood < lastFlood);
s = tick(0.1, 0, 0, 1);
for (let i = 0; i < 30 && s.station !== 1; ++i) s = tick(0.3);
assert.equal(s.station, 1);
assert.equal(s.below, 0);
tick(0.1, 0, 32768);
const initial = tick(0.15, 4);
const manual = tick(0.5, 4);
assert(
  !manual.automatic &&
    manual.braceMain > initial.braceMain &&
    manual.braceFore === initial.braceFore,
);
console.log("Floodwater, pumping, ladder and independent yards OK");
