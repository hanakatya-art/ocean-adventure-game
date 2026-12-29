import { icon } from "./icons.js";

export const bearing = (angle) =>
  ((Math.round(90 - (angle * 180) / Math.PI) % 360) + 360) % 360;
export const degrees = (angle) => String(bearing(angle)).padStart(3, "0") + "°";
export const range = (m) =>
  m >= 1000 ? (m / 1000).toFixed(2) + " km" : Math.round(m) + " m";
export function route(s, mark) {
  if (!mark) return null;
  const dx = mark[0] - s.ship[0],
    dy = mark[1] - s.ship[1];
  return { distance: Math.hypot(dx, dy), angle: Math.atan2(dy, dx) };
}
function coastTile(hazards) {
  const tile = document.createElement("canvas"),
    n = 1024;
  tile.width = tile.height = n;
  const ctx = tile.getContext("2d"),
    img = ctx.createImageData(n, n);
  for (let j = 0; j < n; j++)
    for (let i = 0; i < n; i++) {
      const a = ((n - 1 - j) * n + i) * 2,
        b = (j * n + i) * 4;
      const dist = (hazards[a] - 128) / 8,
        height = (hazards[a + 1] - 32) / 4;
      let rgba;
      if (dist < 0) {
        const dh = hazards[Math.max(1, a - 1)] - hazards[a + 1],
          ridge = 188 + Math.min(40, dh * 6);
        rgba =
          height < 1.44
            ? [240, 206, 137, 255]
            : [ridge, ridge + 4, ridge - 58, 255];
      } else {
        rgba =
          dist < 1.91
            ? [126, 224, 200, 222]
            : [63, 157, 158, 186 * Math.max(0, 1 - dist / 15)];
      }
      img.data.set(rgba, b);
    }
  ctx.putImageData(img, 0, 0);
  return tile;
}
export function chart(host, { game, hazards }, opt, close) {
  const { limit, sector, islands } = game.atlas;
  const tile = coastTile(hazards);
  const spans = [500, sector * 1.5, sector * 6, 2 * limit];
  let zoom = 0,
    centre = [0, 0],
    follow = true,
    last = null;
  host.innerHTML =
    '<section class="atlas-panel glass"><header><b>' +
    icon("map") +
    ' 항해도</b><small>100 km × 100 km</small><button class="close" aria-label="닫기">' +
    icon("back") +
    '</button></header><div class="chart-box"><canvas aria-label="해도에서 목적지를 선택하세요"></canvas></div><div class="chart-actions">' +
    spans
      .map(
        (v, i) =>
          '<button data-zoom="' +
          i +
          '">' +
          range(v).replace(".00", "") +
          "</button>",
      )
      .join("") +
    '<button id="centre">' +
    icon("crosshair") +
    ' 내 배</button></div><footer><span>해도를 눌러 목적지 지정</span><button id="unmark">표시 지우기</button></footer></section>';
  const canvas = host.querySelector("canvas"),
    g = canvas.getContext("2d");
  const text = host.querySelector("footer span"),
    unmark = host.querySelector("#unmark");
  const keys = Array.from(host.querySelectorAll("[data-zoom]"));
  host.querySelector(".close").onclick = close;
  host.querySelector("#centre").onclick = () => {
    follow = true;
    zoom = 0;
    draw(last);
  };
  unmark.onclick = () => {
    opt.mark = null;
    draw(last);
  };
  function magnify(i) {
    const prev = zoom;
    zoom = Math.min(spans.length - 1, Math.max(0, i));
    if (zoom !== prev && zoom === spans.length - 1) follow = true;
    draw(last);
  }
  keys.forEach((b, i) => (b.onclick = () => magnify(i)));
  canvas.onwheel = (e) => {
    e.preventDefault();
    magnify(zoom + Math.sign(e.deltaY));
  };
  let press = null;
  canvas.onpointerdown = (e) => {
    press = { x: e.clientX, y: e.clientY, at: centre.slice(), moved: false };
    canvas.setPointerCapture(e.pointerId);
  };
  canvas.onpointermove = (e) => {
    if (!press) return;
    const dx = e.clientX - press.x,
      dy = e.clientY - press.y;
    if (Math.hypot(dx, dy) < 5 && !press.moved) return;
    press.moved = true;
    if (zoom === spans.length - 1) return;
    follow = false;
    const scale = spans[zoom] / canvas.clientWidth;
    centre = [press.at[0] - dx * scale, press.at[1] + dy * scale];
    draw(last);
  };
  canvas.onpointercancel = () => {
    press = null;
  };
  canvas.onpointerup = (e) => {
    if (!press) return;
    if (!press.moved) {
      const rect = canvas.getBoundingClientRect();
      const x = (e.clientX - rect.x) / rect.width - 0.5,
        y = 0.5 - (e.clientY - rect.y) / rect.height;
      opt.mark = [centre[0] + spans[zoom] * x, centre[1] + spans[zoom] * y];
    }
    press = null;
    draw(last);
  };
  function show(s) {
    follow = true;
    draw(s);
  }
  function draw(s) {
    if (!s || host.hidden) return;
    last = s;
    const w = canvas.clientWidth;
    if (!w) return;
    const dpi = Math.min(devicePixelRatio || 1, 2);
    canvas.width = canvas.height = Math.floor(w * dpi);
    g.scale(dpi, dpi);
    const span = spans[zoom],
      m = w / span,
      half = span * 0.5;
    if (follow) centre = [s.ship[0], s.ship[1]];
    centre = centre.map((v) =>
      Math.max(-limit + half, Math.min(limit - half, v)),
    );
    const px = (x) => w * 0.5 + (x - centre[0]) * m,
      py = (y) => w * 0.5 - (y - centre[1]) * m;
    const bg = g.createLinearGradient(0, 0, w, w);
    bg.addColorStop(0, "#113f50");
    bg.addColorStop(0.7, "#0a2d40");
    bg.addColorStop(1, "#082636");
    g.fillStyle = bg;
    g.fillRect(0, 0, w, w);
    const grid = [50, 1000, 4000, 10000][zoom];
    g.strokeStyle = "#6ba3a740";
    g.lineWidth = 1;
    for (let i = 0; i <= 1; i++) {
      const start = Math.ceil((centre[i] - half) / grid);
      for (let j = start; j <= start + span / grid; j++) {
        const a = i ? py(j * grid) : px(j * grid);
        g.beginPath();
        g.moveTo(i ? 0 : a, i ? a : 0);
        g.lineTo(i ? w : a, i ? a : w);
        g.stroke();
      }
    }
    for (const [x, y, angle, factor] of islands) {
      const cx = px(x),
        cy = py(y),
        r = 256 * m * factor;
      if (cx < -r || cx > w + r || cy < -r || cy > w + r) continue;
      if (r > 7) {
        g.save();
        g.translate(cx, cy);
        g.rotate(-angle);
        g.drawImage(tile, -r, -r, r * 2, r * 2);
        g.restore();
      } else {
        g.fillStyle = "#c2cda5";
        g.beginPath();
        g.arc(cx, cy, 1.53, 0, Math.PI * 2);
        g.fill();
      }
    }
    const sx = px(s.ship[0]),
      sy = py(s.ship[1]),
      dest = route(s, opt.mark);
    g.lineJoin = "round";
    if (dest) {
      const tx = px(opt.mark[0]),
        ty = py(opt.mark[1]);
      g.strokeStyle = "#f7cc76";
      g.lineWidth = 1.5;
      g.setLineDash([4, 4]);
      g.beginPath();
      g.moveTo(sx, sy);
      g.lineTo(tx, ty);
      g.stroke();
      g.setLineDash([]);
      g.beginPath();
      g.arc(tx, ty, 7, 0, Math.PI * 2);
      g.stroke();
      g.fillStyle = "#ffcf7d";
      g.fillRect(tx - 2, ty - 2, 4, 4);
    }
    if (s.chapter > 0) {
      const gx = px(s.gate[0]),
        gy = py(s.gate[1]);
      g.save();
      g.translate(gx, gy);
      g.strokeStyle = "#58edda";
      if (zoom === 0) {
        g.setLineDash([3, 5]);
        g.beginPath();
        g.arc(0, 0, (s.gateRange * w) / spans[zoom], 0, Math.PI * 2);
        g.stroke();
        g.setLineDash([]);
      }
      g.beginPath();
      g.moveTo(0, -8);
      g.lineTo(7, 0);
      g.lineTo(0, 8);
      g.lineTo(-7, 0);
      g.closePath();
      g.fillStyle = "#164750";
      g.fill();
      g.lineWidth = 1.9;
      g.stroke();
      if (zoom < 2) {
        g.font = "bold 13px sans-serif";
        g.textAlign = "left";
        g.fillStyle = "#aaffea";
        g.shadowColor = "#001b26";
        g.shadowBlur = 4;
        g.fillText("물비늘 석문", 12, -10);
      }
      g.restore();
    }
    if (zoom < 2 && s.enemyHp > 0) {
      g.save();
      g.translate(px(s.enemy[0]), py(s.enemy[1]));
      g.rotate(Math.PI * 0.25);
      g.fillStyle = "#ff8265";
      g.fillRect(-4, -4, 8, 8);
      g.restore();
    }
    g.save();
    g.translate(sx, sy);
    g.rotate(Math.PI * 0.5 - s.ship[3]);
    g.lineWidth = 1.5;
    g.strokeStyle = "#072635";
    g.fillStyle = "#63fff0";
    g.beginPath();
    g.moveTo(0, -11);
    g.lineTo(7, 8);
    g.lineTo(0, 5);
    g.lineTo(-7, 8);
    g.closePath();
    g.fill();
    g.stroke();
    g.restore();
    g.font = "bold 12px system-ui";
    g.textAlign = "center";
    g.fillStyle = "#ffdf9e";
    g.fillText("N", w - 24, 20);
    g.beginPath();
    g.moveTo(w - 24, 25);
    g.lineTo(w - 29, 39);
    g.lineTo(w - 24, 36);
    g.lineTo(w - 19, 39);
    g.fill();
    g.fillStyle = "#071d29ce";
    g.fillRect(8, w - 32, 95, 24);
    g.textAlign = "left";
    g.fillStyle = "#ebf4ef";
    g.fillText("1칸  " + range(grid).replace(".00", ""), 17, w - 15);
    const x = s.ship[0],
      y = s.ship[1];
    g.textAlign = "right";
    g.fillText(
      (x < 0 ? "W " : "E ") +
        (Math.abs(x) / 1000).toFixed(2) +
        "   " +
        (y < 0 ? "S " : "N ") +
        (Math.abs(y) / 1000).toFixed(2) +
        " km",
      w - 11,
      w - 15,
    );
    keys.forEach((b, k) => b.classList.toggle("selected", k === zoom));
    text.textContent = dest
      ? degrees(dest.angle) + "　·　" + range(dest.distance) + "　남음"
      : s.chapter === 1
        ? "물비늘 석문　" +
          degrees(route(s, s.gate).angle) +
          " · " +
          range(s.gateDistance)
        : "해도를 눌러 목적지 지정";
    unmark.hidden = !dest;
  }
  return { draw, show };
}
