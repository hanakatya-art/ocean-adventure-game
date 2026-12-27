import { icon } from "./icons.js";
import { route, degrees, bearing, range } from "./chart.js";

const places = [
  "조타륜",
  "돛줄",
  "닻",
  "좌현 후미포",
  "좌현 중앙포",
  "좌현 선수포",
  "우현 후미포",
  "우현 중앙포",
  "우현 선수포",
  "선체 수리",
];
const notices = [
  "",
  "조금 더 가까이 다가가세요",
  "닻을 내립니다",
  "닻을 올립니다",
  "포탄 발사",
  "재장전 중",
  "해적선 명중",
  "해적선 격침",
  "암초와 충돌했습니다",
  "선체 피격",
  "판자를 덧대고 수리했습니다",
  "수리할 곳이 없습니다",
  "배가 침몰했습니다",
  "해역 경계에 도착했습니다",
  "장비를 사용 중입니다",
  "이동할 공간이 없습니다",
  "해적선과 충돌했습니다",
  "과녁 명중",
  "권총 발사",
];
const viewNames = [
  "보리",
  "추적",
  "범선",
  "종바위섬",
  "초승달섬",
  "송곳바위",
  "상공",
  "선체",
  "석양",
];
const weatherNames = ["맑음", "폭풍우", "눈", "태풍"];
const weatherIcons = ["sun", "storm", "snow", "cyclone"];
const dock = [
  ["5", "wheel", "조타륜"],
  ["6", "sail", "돛"],
  ["7", "anchor", "닻"],
  ["8", "port", "좌현포"],
  ["9", "starboard", "우현포"],
  ["F", "hammer", "수리"],
];
const items = [
  ["Z", "sword", "검"],
  ["X", "pistol", "권총"],
  ["G", "scope", "망원경"],
  ["M", "map", "해도"],
];
const key = (k) => "<kbd>" + k + "</kbd>";
const slot = ([k, i, label]) =>
  '<button data-key="' +
  k +
  '" aria-label="' +
  label +
  " " +
  k +
  '">' +
  icon(i) +
  "<span>" +
  label +
  "</span>" +
  key(k) +
  "</button>";
const round = (a, i, title) =>
  '<button class="glass round" data-key="' +
  a +
  '" title="' +
  title +
  '" aria-label="' +
  title +
  '">' +
  icon(i) +
  "</button>";
const pick = (a, b, c = "") =>
  '<button data-key="' + a + '">' + b + (c ? key(c) : "") + "</button>";
const element = (id) => document.getElementById(id);
const weatherMenu = weatherNames
  .map((name, i) => pick(String(i + 1), icon(weatherIcons[i]) + name, i + 1))
  .join("");
const views = viewNames
  .map((v, i) =>
    pick("view" + i, v, ["0", "C", "", "", "", "", "", "V", "B"][i]),
  )
  .join("");
function template() {
  return [
    '<div id="hud">',
    '<div id="ship" class="glass"><div id="crest">' +
      icon("ship") +
      '</div><div class="ship-data"><div class="ship-title"><b>윈드워드호</b><span id="hp"></span></div><div class="gauge"><div id="health"></div></div><div class="stat-line"><span id="speed"></span><span id="sails"></span><span id="anchor"></span></div></div></div>',
    '<div id="flow" class="glass">' +
      icon("wind") +
      '<span id="wind"></span><i></i><span id="current"></span></div>',
    '<div id="damage" class="glass" hidden></div>',
    '<div id="compass"><div class="tape"><div id="ticks"></div></div><div class="needle"></div><span id="bearing"></span><div id="goal" class="glass" hidden></div></div>',
    '<div id="top"><button id="weather" data-key="weather" class="glass"></button>' +
      round("views", "camera", "시점 C") +
      round("audio", "mute", "효과음") +
      round("P", "pause", "일시정지 P") +
      "</div>",
    '<div id="weather-list" hidden class="choices glass">' +
      weatherMenu +
      "<hr>" +
      pick("day", "낮") +
      pick("sunset", "노을", "B") +
      pick("N", "밤", "N") +
      pick("T", "시간 흐름", "T") +
      "</div>",
    '<div id="views" hidden class="choices glass">' +
      views +
      "<hr>" +
      pick("H", "화면 정보 숨기기", "H") +
      "</div>",
    '<div id="tools" class="glass">' + items.map(slot).join("") + "</div>",
    '<div id="enemy" hidden>해적선 <b></b><div></div></div><div id="toast" class="glass" role="status" hidden></div>',
    '<div id="controls"><div id="hint" class="glass" hidden></div><div id="actions"></div><div id="dock" class="glass">' +
      dock.map(slot).join("") +
      "</div></div>",
    '<div id="pad">' +
      ["W", "A", "S", "D"]
        .map(
          (k, i) =>
            '<button data-hold="' +
            k +
            '" aria-label="' +
            k +
            '"><svg viewBox="0 0 24 24" style="transform:rotate(' +
            [0, -90, 180, 90][i] +
            'deg)"><path d="M4 15 12 7 20 15" fill="none" stroke="currentColor" stroke-width="3" stroke-linecap="round" stroke-linejoin="round"/></svg></button>',
        )
        .join("") +
      '<button data-key="sprint" id="run">달리기</button></div>',
    '<div id="keys"><span>' +
      key("WASD") +
      " 이동</span><span>" +
      key("Shift") +
      " 달리기</span><span>" +
      key("Space") +
      " 점프</span></div>",
    '<div id="viewName"><span>' +
      key("C") +
      " 시점</span><span>" +
      key("B") +
      " 석양</span><span>" +
      key("H") +
      " UI</span></div>",
    '</div><div id="lens" hidden></div><div id="reticle" hidden></div>',
    '<div id="atlas" class="modal" hidden></div>',
    '<div id="hold" class="modal" hidden><section class="glass pause"><div class="badge">' +
      icon("wheel") +
      '</div><h2>일시정지</h2><div class="quality">' +
      pick("q0", "가볍게") +
      pick("q1", "표준") +
      pick("q2", "선명하게") +
      "</div>" +
      pick("P", "계속 항해하기", "P") +
      pick("restart", "처음부터 다시 시작", "R") +
      "</section></div>",
    '<div id="lost" class="modal" hidden><section class="glass pause"><div class="badge">' +
      icon("anchor") +
      "</div><h2>배가 침몰했습니다</h2>" +
      pick("restart", "다시 출항하기", "R") +
      "</section></div>",
  ].join("");
}
function put(el, str) {
  if (el.textContent !== str) el.textContent = str;
}
const percent = (x) => Math.round(x * 100) + "%";
function heading(angle) {
  const i = Math.round(bearing(angle) / 45) % 8;
  return ["북", "북동", "동", "남동", "남", "남서", "서", "북서"][i];
}
function context(s, opt) {
  const action = (k, text, code = k) =>
    '<button data-key="' +
    code +
    '" class="glass">' +
    key(k) +
    " " +
    text +
    "</button>";
  const cancel = action("E", "놓기");
  if (s.goal >= 0)
    return [places[s.goal] + " 쪽으로 이동 중", action("E", "멈추기")];
  if (s.station === 0) {
    const way = s.steerage < 0.01 ? "돛을 펴고 속력을 내세요" : "A D 조타";
    return [
      way +
        "　·　" +
        (s.rudder > 0.005 ? "좌현 " : s.rudder < -0.005 ? "우현 " : "중앙 ") +
        percent(Math.abs(s.rudder)),
      action("Space", "중앙") + cancel,
    ];
  }
  if (s.station === 1)
    return [
      "돛　" + percent(s.canvas) + "　·　W 펼치기　S 접기",
      action("Space", s.canvasGoal > 0.5 ? "접기" : "펼치기") + cancel,
    ];
  if (s.station === 2)
    return [s.anchorGoal ? "닻 내리는 중" : "닻 올리는 중", cancel];
  if (s.station === 9)
    return [
      (s.progress < 0.215
        ? "작업 발판 이동"
        : s.progress < 0.365
          ? "판자 덧대기"
          : s.progress < 0.765
            ? "못 박기"
            : "갑판 복귀") +
        "　·　" +
        percent(s.progress),
      action("E", "중단"),
    ];
  if (s.station >= 3) {
    const text =
      places[s.station] +
      "　·　A D 좌우 " +
      s.aim.toFixed(1) +
      "°　W S 높이 " +
      s.elevation.toFixed(1) +
      "°";
    return [
      text,
      action(
        "Space",
        s.reload > 0 ? "재장전 " + s.reload.toFixed(1) + "초" : "발사",
      ) + cancel,
    ];
  }
  const touch = opt.touch ? action("Space", "점프") : "";
  const use = s.nearby >= 0 ? action("E", places[s.nearby]) : "";
  if (s.tool) {
    const label =
      s.tool === 1
        ? "베기"
        : s.tool === 2
          ? s.powder > 0
            ? "재장전 " + s.powder.toFixed(1) + "초"
            : "발사"
          : s.scoped
            ? "내리기"
            : "들기";
    return [
      s.scoped
        ? "망원경　·　" + (4.5 / opt.zoom).toFixed(1) + "배"
        : s.tool === 2
          ? "부싯돌 권총　·　클릭으로 발사"
          : s.tool === 1
            ? "선원용 검　·　클릭으로 베기"
            : "망원경",
      action("J", label) + action("Q", "넣기") + use + touch,
    ];
  }
  return [opt.mode > 0 ? "시점　·　" + viewNames[opt.mode] : "", use + touch];
}
export function hud(opt, scene) {
  const root = element("interface");
  root.innerHTML = template();
  const els = {};
  for (const el of root.querySelectorAll("[id]")) els[el.id] = el;
  let buttons = "",
    weather = "",
    notice = "",
    showAudio;
  const gauge = els.health;
  const belt = Array.from(els.dock.children);
  const tools = Array.from(els.tools.children);
  const rose = ["N", "NE", "E", "SE", "S", "SW", "W", "NW"];
  for (let i = -16; i <= 88; i++) {
    const a = document.createElement("i");
    if (i % 9 === 0) {
      a.className = "major";
      a.textContent = rose[(i / 9 + 8) % 8];
    } else if (i % 3 === 0) a.className = "minor";
    a.style.left = i * 12 + "px";
    els.ticks.appendChild(a);
  }
  function update(s) {
    els.hud.hidden = opt.hidden;
    els.atlas.hidden = !opt.map;
    els.hold.hidden = !opt.paused;
    els.lost.hidden = !s.lost || opt.paused || opt.map;
    els.lens.hidden = !(s.scoped && opt.mode === 0);
    els.reticle.hidden = !((s.scoped || s.tool === 2) && opt.mode === 0);
    els["weather-list"].hidden = opt.menu !== "weather";
    els.views.hidden = opt.menu !== "views";
    if (opt.hidden) return;
    if (showAudio !== opt.audio) {
      showAudio = opt.audio;
      els.top.querySelector('[data-key="audio"]').innerHTML = icon(
        opt.audio ? "sound" : "mute",
      );
    }
    root.classList.toggle("touch", opt.touch);
    root.classList.toggle("looking", !els.lens.hidden);
    els.keys.hidden = s.station >= 0 || s.goal >= 0;
    els.run.classList.toggle("selected", Boolean(opt.run));
    put(els.hp, Math.ceil(s.hp) + " / 100");
    gauge.style.width = s.hp + "%";
    gauge.style.background =
      s.hp <= 40 ? "#fa7759" : s.hp <= 76 ? "#ffbd68" : "";
    put(els.speed, (s.speed * 1.94384).toFixed(1) + " kn");
    put(els.sails, "돛 " + percent(s.canvas));
    put(
      els.anchor,
      s.anchor > 0.95
        ? "정박"
        : s.anchor > 0.04
          ? "닻 " + percent(s.anchor)
          : "닻 올림",
    );
    put(
      els.wind,
      heading(s.windAngle) + " " + Math.round(opt.climate.wind) + " m/s",
    );
    put(
      els.current,
      "해류 " +
        heading(Math.atan2(s.current[1], s.current[0])) +
        " " +
        Math.hypot(s.current[0], s.current[1]).toFixed(1),
    );
    els.damage.hidden = !s.wounds && s.flood < 0.009;
    put(els.damage, "파손 " + s.wounds + "곳　·　침수 " + percent(s.flood));
    const active = s.goal >= 0 ? s.goal : s.station;
    belt.forEach((btn, i) =>
      btn.classList.toggle(
        "selected",
        active >= 0 &&
          i === (active < 3 ? active : active < 6 ? 3 : active < 9 ? 4 : 5),
      ),
    );
    belt[5].classList.toggle("urgent", s.wounds > 0 && active !== 9);
    tools.forEach((btn, i) =>
      btn.classList.toggle("selected", s.tool === i + 1),
    );
    const angle =
      s.scoped && opt.mode === 0
        ? Math.atan2(s.focus[1] - s.eye[1], s.focus[0] - s.eye[0])
        : s.ship[3];
    put(els.bearing, degrees(angle));
    const compass = (450 - (angle * 180) / Math.PI) % 360;
    els.ticks.style.transform = "translateX(" + -compass * 2.4 + "px)";
    const dest = route(s, opt.mark);
    els.goal.hidden = !dest;
    if (dest)
      put(
        els.goal,
        dest.distance < 15
          ? "목적지 도착"
          : "목적지　" + degrees(dest.angle) + " · " + range(dest.distance),
      );
    const night = opt.minutes < 360 || opt.minutes >= 1080;
    const time = [Math.floor(opt.minutes / 60), Math.floor(opt.minutes % 60)]
      .map((x) => String(x).padStart(2, "0"))
      .join(":");
    const forecast =
      icon(night && !opt.weather ? "moon" : weatherIcons[opt.weather]) +
      "<span>" +
      weatherNames[opt.weather] +
      "</span><b>" +
      time +
      "</b>";
    if (forecast !== weather) {
      els.weather.innerHTML = forecast;
      weather = forecast;
    }
    const [status, html] = context(s, opt);
    els.hint.hidden = !status;
    put(els.hint, status);
    if (buttons !== html) {
      buttons = html;
      els.actions.innerHTML = html;
    }
    for (const el of root.querySelectorAll(".choices button,.quality button")) {
      const k = el.dataset.key;
      el.classList.toggle(
        "selected",
        k === "view" + opt.mode ||
          k === "q" + opt.quality ||
          k === String(opt.weather + 1) ||
          (k === "T" && opt.cycle),
      );
    }
    const message =
      s.resetTime > 0.14
        ? "다시 출항　" + percent(s.resetTime / 1.25)
        : s.warning > 0
          ? "해적선 포격 임박　" + s.warning.toFixed(1) + "초"
          : notices[s.notice] || "";
    if (message !== notice) {
      notice = message;
      els.toast.hidden = !message;
      put(els.toast, message);
      els.toast.classList.toggle(
        "alert",
        s.warning > 0 || [8, 9, 16].includes(s.notice),
      );
    }
    const point =
      (s.engaged ||
        (s.station >= 3 && s.station < 9) ||
        s.tool === 2 ||
        s.scoped) &&
      s.enemyHp > 0
        ? scene.project(s.enemy, false, 6.12)
        : null;
    els.enemy.hidden = !point;
    if (point) {
      els.enemy.style.left = point[0] + "px";
      els.enemy.style.top = point[1] + "px";
      put(els.enemy.querySelector("b"), Math.ceil(s.enemyHp));
      els.enemy.querySelector("div").style.width = s.enemyHp + "%";
    }
  }
  return { update, els };
}
