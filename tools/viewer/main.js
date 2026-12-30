import { world } from "./world.js";
import { load } from "./assets.js";
import { hud } from "./hud.js";
import { chart } from "./chart.js";
import { sound } from "./sound.js";

const bits = {
  W: 1,
  S: 2,
  A: 4,
  D: 8,
  Space: 16,
  E: 32,
  F: 64,
  Shift: 128,
  Q: 256,
  R: 512,
  Z: 1024,
  X: 2048,
  G: 4096,
  J: 8192,
  Y: 16384,
  K: 32768,
  reef: 65536,
  L: 131072,
};
const alias = {
  ArrowUp: "W",
  ArrowDown: "S",
  ArrowLeft: "A",
  ArrowRight: "D",
  ShiftLeft: "Shift",
  ShiftRight: "Shift",
};
const shortcuts = {
  5: 0,
  6: 1,
  7: 2,
  8: 4,
  9: 7,
  O: 10,
  U: 11,
  I: 12,
  locker: 13,
};
const named = (code) => alias[code] || code.replace(/^(Key|Digit)/, "");
const clamp = (v, a, b) => Math.min(b, Math.max(a, v));
const canvas = document.querySelector("#view");
const loading = document.getElementById("loading");
const status = document.getElementById("status");

async function start() {
  const assets = await load((f) => {
    document.querySelector("#progress").value = f;
    status.textContent =
      f < 0.46
        ? "섬과 암초를 확인하고 있어요…"
        : f < 0.99
          ? "배에 장비를 싣고 있어요…"
          : "출항 준비 중…";
  });
  const { game } = assets;
  // Browsers may disable storage for local HTML files or private windows.
  // A saved log contains only the story milestone, never position or input.
  const logKey = "ocean-adventure/windward/0.8";
  function storeLog(chapter) {
    try {
      localStorage.setItem(logKey, String(chapter));
    } catch {}
  }
  try {
    const saved = Number(localStorage.getItem(logKey));
    if (Number.isInteger(saved)) game.restoreLog(saved);
  } catch {}
  const touch =
    navigator.maxTouchPoints > 0 && matchMedia("(pointer:coarse)").matches;
  const opt = {
    mode: 0,
    pan: 0,
    tilt: 0,
    zoom: 1,
    quality: touch ? 1 : 2,
    climate: { ...SEA_DATA.weather[0] },
    minutes: 840,
    cycle: false,
    weather: 0,
    paused: false,
    map: false,
    hidden: false,
    menu: "",
    mark: null,
    audio: false,
    touch,
    run: false,
    reduced: matchMedia("(prefers-reduced-motion:reduce)").matches,
  };
  let s = game.read(opt);
  const scene = world(canvas, assets, s);
  const ui = hud(opt, scene),
    fx = sound(),
    map = chart(ui.els.atlas, assets, opt, () => command("M"));
  const held = new Map();
  let press = 0,
    goal = -1,
    time = null,
    drag = null,
    dirty = true;
  function clear() {
    held.clear();
    document
      .querySelectorAll("#pad .holding")
      .forEach((b) => b.classList.remove("holding"));
    press = 0;
    goal = -1;
    drag = null;
  }
  function camera(mode, reset = true) {
    if (reset || opt.mode !== mode)
      Object.assign(opt, { pan: 0, tilt: 0, zoom: 1 });
    opt.mode = mode;
    if (mode === 8) {
      opt.minutes = 1060;
      opt.cycle = false;
    }
    dirty = true;
  }
  function command(k) {
    if (k === "Enter" && !opt.paused && !opt.map && !s.lost) {
      if (s.chapter === 2) k = "locker";
      else if (!ui.els.journal.hidden && !ui.els.ui.hidden)
        k = ui.els.nextStep.dataset.key || "";
    }
    if (k === "Slash") k = "P";
    if (k === "Escape") k = opt.menu ? "close" : opt.map ? "M" : "P";
    if (k === "restart") {
      const log = s.lost ? s.chapter : 0;
      game.reset();
      game.restoreLog(log);
      storeLog(log);
      clear();
      camera(0);
      opt.paused = opt.run = opt.hidden = opt.map = false;
      opt.mark = null;
      opt.menu = "";
      s = game.read(opt);
    } else if (k === "M" && !opt.paused && !s.lost) {
      opt.map = !opt.map;
      opt.menu = "";
      clear();
      ui.update(s);
      if (opt.map) map.show(s);
    } else if (k === "P" && !opt.map && !s.lost) {
      clear();
      opt.paused = !opt.paused;
      opt.menu = "";
    } else if (k === "audio") {
      opt.audio = !opt.audio;
      fx.toggle(opt.audio);
    } else if (/^q[0-2]$/.test(k)) opt.quality = Number(k.slice(1));
    else if (opt.map || opt.paused) return;
    else if (k === "motion") opt.reduced = !opt.reduced;
    else if (k === "home") camera(opt.mode);
    else if (k === "views" || k === "weather")
      opt.menu = k === opt.menu ? "" : k;
    else {
      if (!["1", "2", "3", "4", "N", "T"].includes(k)) opt.menu = "";
      if (
        s.passage &&
        (k in shortcuts ||
          /^station[0-8]$/.test(k) ||
          ["Z", "X", "G", "F", "locker"].includes(k))
      )
        return;
      if (k in shortcuts || /^station[0-8]$/.test(k)) {
        camera(0);
        goal = shortcuts[k] ?? Number(k.slice(-1));
      }
      if (k in bits) {
        if ("ZXG".includes(k)) camera(0, false);
        if (k === "F") camera(0);
        if (k === "R" && s.lost) camera(0);
        press |= k === "J" && s.station === 1 ? bits.reef : bits[k];
      }
      if ("1234".includes(k) && k.length === 1) opt.weather = Number(k) - 1;
      if (k === "C") camera(opt.mode >= 7 ? 0 : opt.mode + 1);
      if (k === "V") camera(opt.mode === 7 ? 0 : 7);
      if (k === "0") camera(0);
      if (/^view[0-8]$/.test(k)) camera(+k.slice(4));
      if (k === "B") camera(opt.mode === 8 ? 0 : 8);
      if (k === "N") {
        opt.minutes = opt.minutes >= 1080 || opt.minutes < 360 ? 840 : 1320;
        opt.cycle = false;
      }
      if (k === "T") opt.cycle = !opt.cycle;
      if (k === "H") opt.hidden = !opt.hidden;
      if (k === "sprint") opt.run = !opt.run;
    }
    dirty = true;
    ui.update(s);
  }
  const root = document.getElementById("interface");
  ui.els.time.addEventListener("input", (e) => {
    opt.cycle = false;
    opt.minutes = Number(e.target.value);
    dirty = true;
    ui.update(s);
  });
  root.addEventListener("click", (e) => {
    const btn = e.target.closest("[data-key]");
    if (btn) {
      command(btn.dataset.key);
      btn.blur();
    }
  });
  root.addEventListener("pointerdown", (e) => {
    const btn = e.target.closest("[data-hold]");
    if (!btn || opt.paused || opt.map) return;
    btn.setPointerCapture(e.pointerId);
    btn.classList.add("holding");
    held.set(e.pointerId, bits[btn.dataset.hold]);
    command(btn.dataset.hold);
  });
  for (const evt of ["pointerup", "pointercancel", "lostpointercapture"])
    root.addEventListener(evt, (e) => {
      held.delete(e.pointerId);
      e.target.closest("[data-hold]")?.classList.remove("holding");
    });
  window.addEventListener("keydown", (e) => {
    if (e.ctrlKey || e.altKey || e.metaKey) return;
    if (e.target === ui.els.time && e.code.startsWith("Arrow")) return;
    const k = named(e.code);
    if (
      e.target instanceof HTMLButtonElement &&
      (k === "Space" || k === "Enter")
    )
      return;
    if (["Space", "W", "A", "S", "D"].includes(k)) e.preventDefault();
    if (e.repeat) return;
    if (k in bits && !opt.paused && !opt.map) held.set(e.code, bits[k]);
    command(k);
  });
  window.addEventListener("keyup", (e) => held.delete(e.code));
  window.addEventListener("blur", clear);
  document.addEventListener("visibilitychange", () => {
    time = null;
    clear();
  });
  window.addEventListener("resize", () => {
    map.draw(s);
    dirty = true;
  });
  canvas.oncontextmenu = (e) => e.preventDefault();
  canvas.onpointerdown = (e) => {
    if (opt.menu) {
      command("close");
      return;
    }
    if (opt.map || opt.paused || drag) return;
    if (e.pointerType === "touch") opt.touch = true;
    canvas.setPointerCapture(e.pointerId);
    drag = {
      id: e.pointerId,
      x: e.clientX,
      y: e.clientY,
      d: 0,
      button: e.button,
    };
  };
  canvas.onpointermove = (e) => {
    if (!drag || e.pointerId !== drag.id) return;
    const dx = e.clientX - drag.x,
      dy = e.clientY - drag.y;
    const speed =
      (s.scoped && opt.mode === 0 ? 0.27 * opt.zoom : s.tool === 2 ? 0.72 : 1) *
      (opt.touch ? 1.32 : 1);
    opt.pan -= dx * 0.006 * speed;
    opt.tilt = clamp(opt.tilt + dy * 0.0045 * speed, -0.82, 1.19);
    drag.d += Math.hypot(dx, dy);
    drag.x = e.clientX;
    drag.y = e.clientY;
    dirty = true;
  };
  canvas.onpointercancel = () => {
    drag = null;
  };
  canvas.onpointerup = (e) => {
    if (!drag || e.pointerId !== drag.id) return;
    if (!drag.button && drag.d < 6) {
      if (s.passage && s.ropeReady) command("E");
      else if (s.tool) command("J");
      else if ((s.station >= 3 && s.station < 9) || s.station === 12)
        command("Space");
      else if (s.station < 0 && s.goal < 0 && s.nearby >= 0) command("E");
      else if (opt.hidden && opt.touch) command("H");
    }
    drag = null;
  };
  canvas.onwheel = (e) => {
    e.preventDefault();
    opt.zoom = clamp(
      opt.zoom * Math.exp(clamp(e.deltaY, -240, 240) * 0.001),
      opt.mode === 0 ? 0.66 : 0.47,
      opt.mode === 0 ? 1.55 : 2.35,
    );
    dirty = true;
  };
  function tick(now) {
    const dt = time == null ? 0 : clamp((now - time) * 0.001, 0, 0.5);
    time = now;
    try {
      if (!opt.paused && !opt.map) {
        const target = SEA_DATA.weather[opt.weather];
        for (const [k, value] of Object.entries(target))
          opt.climate[k] +=
            (value - opt.climate[k]) * (1 - Math.exp(-dt * 2.2));
        if (opt.cycle) opt.minutes = (opt.minutes + dt * 12) % 1440;
        let inputs = opt.run ? 128 : 0;
        for (const bit of held.values()) inputs |= bit;
        const prev = s;
        s = game.step(
          dt,
          inputs,
          press,
          goal,
          scene.forward(),
          s.eye,
          opt.climate,
          opt,
        );
        if (prev.chapter !== s.chapter) storeLog(s.chapter);
        if (prev.time > s.time) {
          camera(0);
          opt.run = opt.hidden = false;
          opt.mark = null;
          s = game.read(opt);
        }
        press = 0;
        goal = -1;
        dirty = true;
        fx.update(s, opt.audio);
      }
      if (dirty) {
        scene.update(s, opt, dt);
        ui.update(s);
        if (loading.isConnected) loading.remove();
        dirty = false;
      }
      requestAnimationFrame(tick);
    } catch (e) {
      failure(e);
    }
  }
  requestAnimationFrame(tick);
}
function failure(e) {
  if (!loading.isConnected) document.body.appendChild(loading);
  document.querySelector("#progress").hidden = true;
  status.textContent =
    "게임을 시작할 수 없습니다. 최신 Chrome 또는 Edge에서 열어 보세요.\n" +
    e.message;
  console.error(e);
}
start().catch(failure);
