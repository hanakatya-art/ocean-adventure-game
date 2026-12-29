// Original one-shot effects. Audio is created only when the player enables it.
export function sound() {
  let ctx,
    buffer,
    nextRush = 0;
  const counters = {};
  function toggle(active) {
    if (!active) {
      ctx?.suspend();
      return;
    }
    if (!ctx) {
      ctx = new AudioContext();
      buffer = ctx.createBuffer(1, ctx.sampleRate * 2, ctx.sampleRate);
      const noise = buffer.getChannelData(0);
      for (let i = 0; i < noise.length; i++) noise[i] = Math.random() * 2 - 1;
    }
    ctx.resume();
  }
  function noise(hz, length, volume, tail) {
    const node = ctx.createBufferSource(),
      filter = ctx.createBiquadFilter(),
      out = ctx.createGain();
    node.buffer = buffer;
    filter.type = "lowpass";
    const at = ctx.currentTime;
    out.gain.setValueAtTime(0.0001, at);
    out.gain.linearRampToValueAtTime(volume, at + 0.006);
    out.gain.exponentialRampToValueAtTime(0.0001, at + length);
    filter.frequency.setValueAtTime(hz, at);
    filter.frequency.exponentialRampToValueAtTime(tail, at + length * 0.83);
    node.connect(filter).connect(out).connect(ctx.destination);
    node.start(at);
    node.stop(at + length);
  }
  function hit(hz, length, volume) {
    const node = ctx.createOscillator(),
      out = ctx.createGain(),
      at = ctx.currentTime;
    node.frequency.setValueAtTime(hz, at);
    node.frequency.exponentialRampToValueAtTime(hz * 0.37, at + length);
    out.gain.setValueAtTime(volume, at);
    out.gain.exponentialRampToValueAtTime(0.0001, at + length);
    node.connect(out).connect(ctx.destination);
    node.start(at);
    node.stop(at + length);
  }
  function update(s, enabled) {
    if (
      ctx &&
      enabled &&
      s.inside &&
      s.ingress > 0 &&
      ctx.currentTime >= nextRush
    ) {
      noise(
        1600 + 500 * Math.sin(s.time),
        1.35,
        0.034 + Math.min(0.075, s.ingress),
        440,
      );
      nextRush = ctx.currentTime + 0.36;
    }
    for (const name of [
      "volleys",
      "enemyShots",
      "hits",
      "splashes",
      "swings",
      "pistolShots",
      "hammerHits",
      "practiceHits",
      "strokes",
      "bites",
      "landed",
      "bells",
    ]) {
      const play = s[name] > counters[name];
      counters[name] = s[name];
      if (!ctx || !enabled || !play) continue;
      if (name === "hammerHits" || name === "practiceHits") {
        hit(440, 0.14, 0.175);
        noise(3900, 0.14, 0.14, 840);
      }
      if (name === "bells") {
        hit(202, 1.6, 0.19);
        hit(391, 1.38, 0.06);
        noise(730, 0.85, 0.045, 125);
      }
      if (name === "bites" || name === "landed") {
        noise(2100, 0.38, 0.125, 480);
        hit(name === "bites" ? 610 : 385, 0.19, 0.065);
      }
      if (name === "strokes") {
        hit(128, 0.24, 0.09);
        noise(1650, 0.52, 0.06, 180);
      }
      if (name === "swings") noise(3660, 0.35, 0.146, 180);
      if (name === "hits") {
        noise(2300, 0.87, 0.6, 120);
        hit(169, 0.33, 0.21);
      }
      if (name === "pistolShots") {
        noise(6700, 0.43, 0.45, 80);
        hit(235, 0.19, 0.19);
      }
      if (name === "splashes") noise(4200, 0.52, 0.21, 800);
      if (name === "volleys" || name === "enemyShots") {
        hit(171, 0.49, 0.26);
        noise(6100, 0.29, 0.56, 310);
        noise(820, 1.55, 1.08, 50);
      }
    }
  }
  return { toggle, update };
}
