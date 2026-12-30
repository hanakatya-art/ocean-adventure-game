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
  "사다리",
  "배수 펌프",
  "낚싯대",
  "식량 보관함",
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
  "닻을 올리고 옆바람에서 전진 속도를 내세요",
  "맞바람을 넘습니다 · 큰돛부터 전환",
  "반대편에서 바람을 받습니다",
  "뱃머리 돌리기를 멈췄습니다",
  "바람에 맞춰 돛을 돌립니다",
  "돛 방향을 고정했습니다",
  "강풍에 대비해 돛을 줄입니다",
  "돛을 모두 펼칩니다",
  "선창에 내려왔습니다",
  "갑판으로 올라왔습니다",
  "선창의 물을 다 뺐습니다",
  "물이 다시 샙니다 · F로 먼저 막으세요",
  "갑판에서 사용할 수 있습니다",
  "물이 차오릅니다 · F 수리 후 U 배수",
  "침몰 위험 · U 배수 펌프",
  "입질이 왔어요!",
  "은빛 비늘에 새겨진 암초를 해도에 옮겼습니다",
  "물고기 한 마리 · 식량 한 끼",
  "놓쳤어요 · 다음 입질을 기다리세요",
  "아직이에요 · 찌가 잠길 때 낚아채세요",
  "보관함이 가득 차 물고기를 놓아줬습니다",
  "식량 소진 · 물고기를 낚으면 다시 달릴 수 있어요",
  "종이 세 번 울리자 선창에서 자물쇠가 풀렸습니다",
  "보냉고 설치 완료 · 이제 여섯 끼를 보관할 수 있어요",
  "선창의 식량을 확인했습니다",
  "한 끼를 먹었습니다",
  "배 가까이 가면 구조줄이 내려옵니다",
  "줄을 잡을 수 있어요",
  "갑판으로 돌아왔습니다",
  "구조줄 가까이 헤엄쳐 가세요",
  "육지에 도착했습니다",
];
const viewNames = [
  "갑판",
  "추적",
  "범선",
  "종바위섬",
  "초승달섬",
  "송곳바위",
  "조감도",
  "선체",
  "석양",
  "1인칭",
];
const weatherNames = ["맑음", "폭풍우", "눈", "태풍"];
const weatherIcons = ["sun", "rain", "snow", "typhoon"];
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
  ["O", "ladder", "선창"],
  ["I", "fish", "낚시"],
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
const pressed = (el, value) => el.setAttribute("aria-pressed", String(value));
function put(el, str) {
  if (el.textContent !== str) el.textContent = str;
}
const percent = (x) => Math.round(x * 100) + "%";
function heading(angle) {
  const i = Math.round(bearing(angle) / 45) % 8;
  return ["북", "북동", "동", "남동", "남", "남서", "서", "북서"][i];
}
function trimPanel(els, s, opt) {
  const sheet = s.station === 1;
  els.sailTrim.hidden = !(sheet || s.station === 0) || !!opt.menu;
  if (els.sailTrim.hidden) return;
  const deg = (v) =>
    Math.abs(v) < 0.5
      ? "0°"
      : (v > 0 ? "좌 " : "우 ") + Math.round(Math.abs(v)) + "°";
  const angle = Math.abs(s.windFrom);
  const point =
    angle < 60
      ? "맞바람"
      : angle < 82
        ? "비스듬한 역풍"
        : angle < 111
          ? "옆바람"
          : angle < 157
            ? "옆뒷바람"
            : "뒷바람";
  put(els.windPoint, point);
  put(
    els.load,
    !s.canvas
      ? "돛 접힘"
      : s.efficiency < 0
        ? "역풍압"
        : "효율 " + percent(s.efficiency),
  );
  const rotate = (el, yaw, y) =>
    el.setAttribute(
      "transform",
      "rotate(" + (-yaw).toFixed(1) + " 52 " + y + ")",
    );
  rotate(els.breeze, s.apparent + 180, 52);
  rotate(els.idealMain, s.braceTarget, 63);
  rotate(els.idealFore, s.braceTarget, 40);
  rotate(els.foreYard, s.braceFore, 40);
  rotate(els.mainYard, s.braceMain, 63);
  put(els.foreDeg, deg(s.braceFore));
  put(els.mainDeg, deg(s.braceMain));
  put(els.targetDeg, deg(s.braceTarget));
  put(els.trimMode.lastElementChild, s.automatic ? "자동" : "수동");
  pressed(els.trimMode, !!s.automatic);
  put(els.mastSelect.lastElementChild, ["두 돛", "큰돛", "앞돛"][s.mast]);
  put(
    els.reef.lastElementChild,
    Math.abs(s.canvasGoal - 0.44) < 0.01 ? "전개" : "돛 줄임",
  );
  put(els.tack.lastElementChild, s.tack ? "취소" : "풍상 전환");
  els.sailTrim.classList.toggle("helming", !sheet);
  const warning = s.strain > 0.98 || s.efficiency < 0 || angle < 60;
  els.sailNote.classList.toggle("caution", !!warning);
  put(
    els.sailNote,
    s.tack
      ? "맞바람 건너는 중"
      : s.strain > 0.98
        ? sheet
          ? "강풍 · J로 돛 줄이기"
          : "강풍 · 6에서 돛 줄이기"
        : angle < 60
          ? "맞바람 · 뱃머리를 틀어주세요"
          : s.efficiency < 0
            ? "돛이 밀립니다 · 방향 전환"
            : "배에서 느끼는 바람 " + s.apparentSpeed.toFixed(1) + " m/s",
  );
}
function nextTask(s) {
  if (s.chapter === 2) return ["locker", "선창 보관함 열기"];
  if (s.chapter !== 1) return ["I", s.chapter ? "식량 낚기" : "은빛고기 낚기"];
  if (s.below) return ["O", "갑판으로"];
  if (s.atGate && s.anchorGoal) return ["G", "종을 살펴보기"];
  if (s.station === 2) return ["", s.anchorGoal ? "정박 중" : "닻 올리는 중"];
  if (s.gateDistance <= s.gateRange) return ["7", "석문 앞에 정박"];
  if (s.anchorGoal) return ["7", "닻 올리기"];
  if (s.canvasGoal < 0.1)
    return s.station === 1 ? ["Space", "돛 펼치기"] : ["6", "돛줄 잡기"];
  const course = degrees(route(s, s.gate).angle);
  return [
    s.station === 0 ? "M" : "5",
    "석문 " + course + " · " + range(s.gateDistance),
  ];
}
function journal(els, scene, s, opt) {
  const playing = !opt.menu && !s.lost && !s.passage && opt.crewView;
  const angling = s.station === 12 && s.fishing < 5;
  const atYards = s.station === 1 || s.station === 0;
  const show =
    playing &&
    !s.scoped &&
    !s.engaged &&
    !s.wounds &&
    !s.flood &&
    !angling &&
    s.goal < 0 &&
    (s.station < 3 || s.station === 12) &&
    !s.tool;
  els.journal.hidden = !show;
  if (show) {
    const [code, text] = nextTask(s);
    els.journal.classList.toggle("starboard", atYards || !!s.below);
    els.journal.classList.toggle("done", !!s.cooler);
    put(
      els.chapter,
      s.cooler ? "보냉고" : "첫 항해　" + (s.chapter + 1) + " / 3",
    );
    put(els.provisions, "식량 " + s.food + " / " + s.capacity);
    els.provisions.classList.toggle("empty", s.food === 0);
    els.provisions.title = "다음 식사까지 " + Math.ceil(s.meal) + "초";
    put(
      els.objective,
      [
        "비늘에 새겨진 지도",
        "물비늘 석문 · " + range(s.gateDistance),
        "세 번 울리는 바다",
        "첫 항해 완료",
      ][s.chapter],
    );
    els.nextStep.dataset.key = code;
    els.nextStep.disabled = !code;
    els.nextKey.hidden = !code;
    put(els.nextKey, code === "locker" ? "Enter" : code);
    put(els.task, text);
  }
  els.survey.hidden = !playing || !s.survey;
  if (!els.survey.hidden) els.listen.style.width = percent(s.survey);
  const pos =
    playing &&
    angling &&
    (s.fishing === 2 || s.fishing === 3) &&
    scene.project(s.parts[s.floatNode], true, 0.22);
  els.floatHint.hidden =
    !pos ||
    pos[0] < 55 ||
    pos[0] > innerWidth - 80 ||
    pos[1] < 100 ||
    pos[1] > innerHeight - 110;
  if (!els.floatHint.hidden) {
    els.floatHint.style.left = pos[0] + "px";
    els.floatHint.style.top = pos[1] + "px";
    els.floatHint.classList.toggle("bite", s.fishing === 3);
    put(els.floatHint, s.fishing === 3 ? "입질!" : "찌");
  }
}

function context(s, opt) {
  const action = (k, text, code = k) =>
    '<button data-key="' +
    code +
    '" class="' +
    (k === "E" || k === "Q" ? "" : "primary") +
    '">' +
    key(k) +
    " " +
    text +
    "</button>";
  const cancel = action("E", "놓기");
  if (s.lost) return ["윈드워드호 침몰 중", action("R", "구조 요청")];
  if (s.passage === 1) return ["바다로 뛰어드는 중", ""];
  if (s.passage === 3)
    return ["줄을 타고 올라가는 중 · " + percent(s.boarding), ""];
  if (s.passage) {
    const bearing = s.paid ? s.ropeBearing : s.shipBearing;
    const look = Math.atan2(s.focus[1] - s.eye[1], s.focus[0] - s.eye[0]);
    const arrow = "↑↗→↘↓↙←↖"[
      (Math.round(((look - bearing) * 4) / Math.PI) + 8) % 8
    ];
    const range = s.paid ? s.ropeDistance : s.shipRange;
    const target =
      arrow + (s.paid ? " 구조줄 " : " 윈드워드호 ") + range.toFixed(1) + " m";
    if (s.ropeReady) return [target, action("E", "줄 잡기")];
    if (s.paid > 0 && s.paid < 0.99)
      return [target + " · " + percent(s.paid), ""];
    if (s.passage === 4)
      return ["섬 탐험 · " + target, opt.touch ? action("Space", "점프") : ""];
    return ["수영 · " + target, ""];
  }
  if (s.goal >= 0)
    return [places[s.goal] + " 쪽으로 이동 중", action("E", "멈추기")];
  if (s.station === 0) {
    const rudder = Math.round(Math.abs(s.rudder) * 35);
    const side = (v) => (v > 0 ? "좌현" : "우현");
    const direction = rudder ? side(s.rudder) + " " + rudder + "°" : "중앙";
    const turn = Math.abs(s.turn);
    const way =
      s.anchor > 0
        ? "닻을 먼저 올리세요"
        : !s.canvas
          ? "돛을 펼치세요"
          : s.steerage < 0.01
            ? "전진 속도 부족"
            : turn > 0.02
              ? side(s.turn) + " 선회 " + turn.toFixed(1) + "°/초"
              : "직진";
    return [
      "A D 조타 / " + direction + " · " + way,
      action("Space", "키 중앙") + cancel,
    ];
  }
  if (s.station === 1)
    return [
      "돛 " + percent(s.canvas) + "　·　W S 크기　A D 방향",
      action("Space", s.canvasGoal > 0.5 ? "접기" : "펼치기") + cancel,
    ];
  if (s.station === 2)
    return [s.anchorGoal ? "닻 내리는 중" : "닻 올리는 중", cancel];
  if (s.station === 13)
    return [
      s.chapter === 2
        ? "보냉고 설치 중"
        : "식량 " + s.food + " / " + s.capacity + "끼",
      cancel,
    ];
  if (s.station === 12) {
    const states = [
      "준비 중",
      "줄 던지는 중",
      "찌를 지켜보세요",
      "지금 낚아채세요!",
      "끌어올리는 중",
      "은빛고기 · " + s.food + " / " + s.capacity + "끼",
    ];
    return [
      states[s.fishing],
      (s.fishing === 3
        ? action("Space", "낚아채기")
        : s.fishing === 5
          ? action("Space", "다시 던지기")
          : "") + cancel,
    ];
  }
  if (s.station === 10)
    return [s.below ? "갑판으로 올라가는 중" : "선창으로 내려가는 중", ""];
  if (s.station === 11)
    return ["펌프 작동 중 · 침수 " + percent(s.flood), action("E", "중단")];
  if (s.station === 9)
    return [
      (s.progress < 0.215
        ? s.below
          ? "나무판 준비"
          : "작업 발판 이동"
        : s.progress < 0.365
          ? "판자 덧대기"
          : s.progress < 0.765
            ? "못 박기"
            : s.below
              ? "구멍 막기"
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
  const touch =
    (opt.touch || innerWidth <= 900) && !s.scoped
      ? action("Space", "점프")
      : "";
  const use =
    s.nearby >= 0
      ? action(
          "E",
          s.nearby === 10
            ? s.below
              ? "갑판으로"
              : "선창으로"
            : places[s.nearby],
        )
      : "";
  if (s.below) return ["", s.nearby >= 10 ? use : action("O", "갑판으로")];
  if (s.survey > 0) return ["", action("Q", "관측 중단")];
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
            ? s.swing > 0
              ? ["가로 베기", "되받아 베기", "올려 베기"][s.cut]
              : "선원용 검　·　클릭으로 베기"
            : "망원경",
      action("J", label) + action("Q", "넣기") + use + touch,
    ];
  }
  return ["", use + touch];
}

function stationMarkers(els, scene) {
  const markers = Array.from({ length: 9 }, (_, i) => {
    const b = document.createElement("button");
    b.className = "beacon";
    b.dataset.key = "station" + i;
    b.innerHTML = icon(dock[i < 3 ? i : i < 6 ? 3 : 4][1]);
    b.title = places[i] + "까지 이동";
    b.setAttribute("aria-label", b.title);
    els.markers.appendChild(b);
    return b;
  });
  return (s, opt) => {
    const visible = [];
    for (const button of markers) button.hidden = true;
    if (
      opt.mode !== 0 ||
      s.below ||
      s.passage ||
      s.nearby >= 9 ||
      s.station !== -1 ||
      s.goal >= 0 ||
      s.lost ||
      s.tool ||
      s.airborne ||
      opt.menu
    )
      return;
    // Show at most four beacons, prioritising the station E will actually use.
    for (let k = 0; k < markers.length && visible.length < 4; k++) {
      const i = k === 0 && s.nearby >= 0 ? s.nearby : k === s.nearby ? 0 : k;
      const [a, b, c] = s.stations[i];
      if (Math.hypot(a - s.body[0], b - s.body[1], c - s.body[2]) > 5.35)
        continue;
      const pos = scene.stationPoint(s, i);
      if (!pos) continue;
      const [x, y] = pos;
      if (
        x < 22 ||
        x > innerWidth - 24 ||
        y < 76 ||
        y > innerHeight - 112 ||
        (x < 273 && y < 323) ||
        (x > innerWidth - 106 && Math.abs(y - innerHeight / 2) < 218) ||
        (Math.abs(x - innerWidth * 0.48) < innerHeight * 0.145 &&
          Math.abs(y - innerHeight * 0.49) < innerHeight * 0.215) ||
        visible.some(([px, py]) => Math.hypot(px - x, py - y) < 54)
      )
        continue;
      const marker = markers[i];
      marker.style.left = x + "px";
      marker.style.top = y + "px";
      pressed(marker, i === s.nearby);
      marker.hidden = false;
      visible.push(pos);
    }
  };
}

export function hud(opt, scene) {
  const root = document.getElementById("interface");
  const els = Object.fromEntries(
    Array.from(root.querySelectorAll("[id]"), (e) => [e.id, e]),
  );
  els.deck.innerHTML = dock.map(slot).join("");
  els.equipment.innerHTML = items.map(slot).join("");
  els.pad.innerHTML =
    ["W", "A", "S", "D"]
      .map(
        (k, i) =>
          '<button data-hold="' +
          k +
          '" aria-label="' +
          ["앞으로", "왼쪽", "뒤로", "오른쪽"][i] +
          '"><svg viewBox="0 0 24 24" style="transform:rotate(' +
          [180, 90, 0, -90][i] +
          'deg)"><use href="#down"/></svg></button>',
      )
      .join("") + '<button id="run" data-key="sprint">달리기</button>';
  const run = els.pad.querySelector("#run");
  els.views.innerHTML = viewNames
    .map((name, i) => '<button data-key="view' + i + '">' + name + "</button>")
    .join("");
  els.weather.innerHTML = weatherNames
    .map(
      (name, i) =>
        '<button data-key="' +
        (i + 1) +
        '">' +
        icon(weatherIcons[i]) +
        name +
        "</button>",
    )
    .join("");
  const markers = stationMarkers(els, scene);
  const select = (row, index) =>
    Array.from(row.children).forEach((b, i) => pressed(b, index === i));
  const quality = root.querySelectorAll(".quality button");
  const cardinal = (angle) => heading(angle) + " " + degrees(angle);
  let buttons = "";
  function update(s) {
    const hidden = opt.hidden && !opt.paused && !s.lost;
    els.ui.hidden = hidden;
    els.deck.hidden = els.equipment.hidden = els.walkHint.hidden = !!s.passage;
    els.show.hidden = !hidden || opt.map;
    els.atlas.hidden = !opt.map;
    els.help.hidden = !opt.paused;
    els.defeat.hidden = s.sink < 0.96 || opt.paused || opt.map;
    els.ui.classList.toggle("sinking", !!s.lost);
    if (hidden || opt.map) return;
    els.weatherPanel.hidden = opt.menu !== "weather";
    els.cameraPanel.hidden = opt.menu !== "views";
    els.skyBtn.setAttribute("aria-expanded", String(!els.weatherPanel.hidden));
    els.camBtn.setAttribute("aria-expanded", String(!els.cameraPanel.hidden));
    if (opt.paused) {
      put(els.sound, opt.audio ? "효과음 켬" : "효과음 끔");
      pressed(els.sound, opt.audio);
      quality.forEach((b, i) => pressed(b, opt.quality === i));
      return;
    }
    els.lens.hidden = !(s.scoped && opt.crewView);
    els.reticle.hidden =
      !!s.survey ||
      s.lost ||
      !((s.scoped || s.tool === 2 || opt.mode === 9) && opt.crewView);
    els.reticle.classList.toggle(
      "small",
      opt.mode === 9 && s.tool !== 2 && !s.scoped,
    );
    if (!els.reticle.hidden)
      els.reticle.style.setProperty(
        "--kick",
        Math.max(0, s.pistolKick).toFixed(3),
      );
    els.ui.classList.toggle("looking", !els.lens.hidden);
    els.ui.classList.toggle(
      "eyeGear",
      opt.mode === 9 && !!s.tool && !opt.touch && !s.scoped,
    );
    // Heading is north-clockwise. Simulation angles are east-counterclockwise.
    put(els.heading, cardinal(s.ship[3]));
    els.needle.style.transform = "rotate(" + (s.ship[3] - s.windAngle) + "rad)";
    put(els.speed, Math.round(opt.climate.wind) + " m/s");
    put(els.currentBearing, cardinal(Math.atan2(s.current[1], s.current[0])));
    put(
      els.currentSpeed,
      (Math.hypot(s.current[0], s.current[1]) * 1.94384).toFixed(1) + " kn",
    );
    put(els.hp, String(Math.ceil(s.hp)));
    els.life.style.width = s.hp + "%";
    els.life.style.background = s.hp < 45 ? "#f2765b" : "";
    put(els.leak, Math.ceil(s.flood * 100) + "%");
    put(
      els.holes,
      s.wounds
        ? "파손 " + s.wounds + "곳"
        : s.hp >= 100
          ? "선체 정상"
          : "누수 없음",
    );
    put(els.knots, (s.speed * 1.94384).toFixed(1));
    put(els.spread, percent(s.canvas));
    trimPanel(els, s, opt);
    put(
      els.anchored,
      s.anchor === 0 ? "올림" : s.anchor === 1 ? "정박" : "작동 중",
    );
    els.hit.style.opacity = opt.reduced ? 0 : Math.min(0.95, s.shock);
    const destination = route(s, opt.mark);
    els.goal.hidden = !destination || !!s.inside || !!s.lost;
    if (destination)
      put(
        els.goal,
        "목적지　" +
          degrees(destination.angle) +
          " · " +
          range(destination.distance),
      );
    put(
      els.viewName,
      opt.mode === 0 && s.inside ? "선창" : viewNames[opt.mode],
    );
    els.ui.classList.toggle("inHold", !!s.below);
    const ladder = els.equipment.querySelector('[data-key="O"]');
    put(ladder.querySelector("span"), s.below ? "갑판" : "선창");
    els.bilgeInfo.hidden =
      !(s.inside || s.flood > 0 || s.wounds) || s.lost || s.scoped;
    if (!els.bilgeInfo.hidden) {
      put(els.depth, Math.round(s.depth * 100) + " cm");
      const flow = s.ingress - s.discharge;
      put(
        els.pumping,
        flow > 0.0001
          ? "유입 +" + (flow * 100).toFixed(1) + "%/초"
          : flow < 0
            ? "배수 중"
            : s.flood > 0
              ? "물 고임"
              : "건조",
      );
      els.rising.style.width = percent(s.flood);
      put(els.hullWork, s.wounds ? "누수 " + s.wounds + "곳" : "누수 없음");
      put(els.pumpName, s.station === 11 ? "작동 중" : "물 빼기");
      els.bilgeInfo.classList.toggle("danger", s.flood > 0.58);
      els.bilgeInfo.classList.toggle(
        "compact",
        s.station === 0 || s.station === 1,
      );
    }
    select(els.views, opt.mode);
    select(els.weather, opt.weather);
    const night = opt.minutes < 360 || opt.minutes >= 1080;
    els.skyIcon.setAttribute(
      "href",
      "#" + (night && !opt.weather ? "moon" : weatherIcons[opt.weather]),
    );
    const clock = [opt.minutes / 60, opt.minutes % 60]
      .map((x) => String(Math.floor(x)).padStart(2, "0"))
      .join(":");
    put(els.clock, clock);
    els.time.value = Math.floor(opt.minutes);
    els.time.setAttribute("aria-valuetext", clock);
    pressed(els.cycle, opt.cycle);
    put(els.cycle, opt.cycle ? "정지" : "재생");
    put(
      els.lightning,
      opt.reduced ? "번개와 피격 섬광 켜기" : "번개와 피격 섬광 끄기",
    );
    const on = s.goal >= 0 ? s.goal : s.station;
    select(els.deck, on < 3 ? on : on < 6 ? 3 : on < 9 ? 4 : on === 9 ? 5 : -1);
    els.deck.lastElementChild.dataset.alarm = String(!!s.wounds && on !== 9);
    select(els.equipment, on === 10 ? 3 : on === 12 ? 4 : s.tool - 1);
    journal(els, scene, s, opt);
    pressed(run, opt.run);
    put(
      run,
      s.passage === 2
        ? opt.run
          ? "천천히"
          : "빠르게"
        : opt.run
          ? "걷기"
          : "달리기",
    );
    const [status, html] = context(s, opt);
    els.readout.hidden = !status;
    put(els.readout, status);
    if (buttons !== html) {
      buttons = html;
      els.actions.innerHTML = html;
    }
    const alert = s.warning > 0 && !s.lost;
    els.warning.hidden = !alert;
    if (alert)
      put(els.warning, "해적선 포격 임박 · " + s.warning.toFixed(1) + "초");
    let message = notices[s.notice] || "";
    if (s.notice === 19) {
      if (s.anchorGoal || s.anchor) message = "먼저 닻을 올리세요";
      else if (s.canvas < 0.2) message = "돛을 20% 이상 펼치세요";
      else if (Math.abs(s.windFrom) > 105)
        message = "옆바람이 될 때까지 뱃머리를 바람 쪽으로 돌리세요";
      else if (s.steerage < 1.45)
        message = "물을 가르는 전진 속력이 2.8노트 이상 필요합니다";
    }
    if (s.resetTime > 0.14)
      message = "다시 출항　" + percent(s.resetTime / 1.25);
    else if ([8, 9, 16].includes(s.notice) && s.damage > 0)
      message +=
        " · 피해 " + Math.round(s.damage) + (s.wounds ? "　F 수리" : "");
    els.report.hidden = !message || alert || s.lost;
    put(els.report, message);
    const distance = Math.hypot(s.ship[0] - s.enemy[0], s.ship[1] - s.enemy[1]);
    els.enemyTag.hidden =
      !!s.survey ||
      !(
        s.engaged ||
        (s.station >= 3 && s.station < 9) ||
        s.tool === 2 ||
        s.scoped
      ) ||
      s.enemyHp <= 0 ||
      distance > 160 ||
      !!opt.menu;
    if (!els.enemyTag.hidden) {
      put(els.distance, Math.round(distance) + " m");
      els.foe.style.width = s.enemyHp + "%";
    }
    markers(s, opt);
  }
  return { els, update };
}
