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
  ...modelNodes("Angler"),
  ...modelNodes("Rescue"),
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
const eyes = { ...view, mode: 9 };
for (let cut = 0; cut < 3; cut++) {
  tick(0.16, 0, 8192 | (cut ? 0 : 1024));
  const first = game.read(eyes);
  assert.equal(first.cut, cut);
  assert(first.cutPhase > 0 && first.cutPhase < 0.4);
  assert.equal(first.firstPerson, 1);
  assert.equal(first.parts[1][6], 0);
  assert(first.parts[9][6] > 0);
  tick(0.4);
  tick(0.24);
}
tick(0.06, 0, 2048 | 8192);
assert(game.read(eyes).pistolKick > 0.65);
assert.equal(game.read(view).firstPerson, 0);
assert(game.read(view).parts[1][6] > 0);
tick(0.46);
assert(Math.abs(game.read(eyes).pistolKick) < 0.06);
game.reset();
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
assert.equal(game.read(eyes).station, 4);
assert.equal(game.read(eyes).firstPerson, 1);
s = game.read(view);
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

// Same controls as the journal buttons. Tracking chapters across reloads
// must unlock the reward exactly once without restoring per-trip food.
assert.deepEqual(modelNodes("TideGate").sort(), ["Gate", "Inlay", "TideBell"]);
game.reset();
s = game.read(view);
assert.equal(s.gate[6], 0);
const until = (predicate, label) => {
  for (let i = 0; i < 72 && !predicate(s); ++i) s = tick(0.25);
  assert(predicate(s), label);
};
s = tick(0.25, 0, 0, 12);
until((state) => state.fishing === 3, "bite at the port rail");
assert.equal(game.names[s.floatNode], "Bobber");
assert(s.parts[s.floatNode][6] > 0);
s = tick(0.25, 0, 16);
until((state) => state.chapter === 1, "silver scale");
assert.equal(s.food, 3);
assert.equal(s.gate[6], 1);
s = tick(0.25, 0, 0, 1);
until((state) => state.station === 1, "at the braces");
s = tick(0.25, 0, 16);
until((state) => state.gateDistance <= state.gateRange, "within sight");
s = tick(0.25, 0, 0, 2);
until((state) => state.atGate, "safe anchorage");
assert.equal(s.hp, 100);
s = tick(0.25, 0, 4096);
until((state) => state.signal > 0.5, "the bell responds");
assert(s.survey > 0 && s.scoped);
until((state) => state.chapter === 2, "seal read");
assert.equal(s.bells, 3);
s = tick(0.25, 0, 0, 13);
until((state) => state.cooler, "icebox fitted");
assert(s.inside && s.capacity === 6);
game.reset();
game.restoreLog(3);
s = game.read(view);
assert(s.cooler && s.capacity === 6 && s.food === 2);
game.restoreLog(99);
assert.equal(game.read(view).chapter, 3);
console.log("Fishing, a real crossing, gate survey and persistent reward OK");

game.reset();
s = tick(0.4, 129, 1);
s = tick(0.5, 129, 16);
assert.equal(s.passage, 1);
s = tick(0.5);
s = tick(0.5);
assert.equal(s.passage, 2);
assert(s.shipRange > 3 && s.nearby === -1);
for (let i = 0; i < 72 && !s.ropeReady; i++) s = tick(0.1, 2);
assert(s.ropeReady && s.paid >= 0.99 && s.ropeDistance < 2.55);
assert(s.parts[s.loopNode][6] > 0.99);
s = tick(0.2, 0, 32);
assert.equal(s.passage, 3);
assert(s.boarding > 0);
for (let i = 0; i < 8; i++) s = tick(0.5);
assert.equal(s.passage, 0);
assert.equal(s.parts[s.loopNode][6], 0);
console.log("Deck jump, swim, rope and reboarding in WebAssembly OK");
