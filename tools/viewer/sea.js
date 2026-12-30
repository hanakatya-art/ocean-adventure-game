import * as T from "three";
import { lowerDeck } from "./hold.js";
import sky from "./sky.glsl";
import waves from "./waves.glsl";
import water from "./water.frag.glsl";
import surface from "./water.vert.glsl";
import { cinematic } from "./cinematic.js";
import { precipitation } from "./precipitation.js";
import { wetMaterial } from "./wet.js";

const { lerp, smoothstep } = T.MathUtils;
const { sin, cos, exp, PI } = Math;
const uniform = (value) => ({ value });
const vector = () => new T.Vector3();
const swells = waves.replace("SWELL_LIST", SEA_DATA.swells);
const header = `
  varying vec3 coord;
  uniform vec4 wx,env,hull,enemyBoat,region;
  uniform vec2 waveBase, submerge;
  uniform vec3 swimmer;
  uniform mat4 toShip;
  uniform float opening;
  uniform vec3 sun;
  uniform float seconds,spin;
  uniform vec3 camRight,camUp,camForward;
  uniform sampler2D mirrorMap,ripples,shelf;
`;
const output = `
  gl_FragColor=vec4(radiance,1.);
  #include <tonemapping_fragment>
  #include <colorspace_fragment>
}`;

function horizon(uniforms) {
  const mesh = new T.Mesh(
    new T.SphereGeometry(4400, 32, 20),
    new T.ShaderMaterial({
      side: T.BackSide,
      depthWrite: false,
      uniforms,
      vertexShader:
        header +
        `void main(){
        coord=vec3(position.x,-position.z,position.y);
        gl_Position=projectionMatrix*viewMatrix*vec4(cameraPosition+position,1.);
    }`,
      fragmentShader:
        header +
        sky +
        `void main(){
        vec3 radiance=OA_skyRadiance(normalize(coord),sun,wx,env,seconds);
    ` +
        output,
    }),
  );
  mesh.frustumCulled = false;
  mesh.renderOrder = 4;
  return mesh;
}

function ocean(uniforms) {
  // Sub-metre sampling close up and increasingly wide strips towards the horizon.
  const plane = new T.PlaneGeometry(2, 2, 338, 338);
  const p = plane.attributes.position;
  const stretch = (n) =>
    n * 78 + Math.sign(n) * Math.pow(Math.abs(n), 9) * 2850;
  for (let i = 0; i < p.count; i++)
    p.setXYZ(i, stretch(p.getX(i)), 0, -stretch(p.getY(i)));
  const mesh = new T.Mesh(
    plane,
    new T.ShaderMaterial({
      uniforms,
      side: T.DoubleSide,
      vertexShader: header + swells + surface,
      fragmentShader:
        header +
        sky +
        swells +
        water +
        `void main(){
        if (opening>0.) {
          // The inverse Three.js matrix returns Y-up ship space. Limit the cutout to the hold.
          vec3 local=(toShip*vec4(coord.x,coord.z,-coord.y,1.)).xyz;
          if (abs(local.x-1.27)<1.82 && abs(local.z)<1.84 && local.y<2.0) discard;
        }
        vec3 eye=vec3(cameraPosition.x,-cameraPosition.z,cameraPosition.y);
        vec3 radiance=OA_seaRadiance(coord,normalize(eye-coord),sun,wx,env,seconds,spin,ripples,shelf,mirrorMap,camRight,camUp,camForward,hull,enemyBoat,eye,1.);
    ` +
        output,
    }),
  );
  mesh.frustumCulled = false;
  return mesh;
}

export function environment(scene, assets, renderer, fx) {
  const boat = assets.models.Windward;
  const hold = lowerDeck(assets);
  const post = cinematic(renderer);
  const mirrorCamera = new T.PerspectiveCamera(),
    deckCamera = new T.PerspectiveCamera();
  const seaClip = [new T.Plane(new T.Vector3(0, 1, 0), -0.03)],
    deckClip = [new T.Plane()];
  const type = renderer.extensions.has("EXT_color_buffer_float")
    ? T.HalfFloatType
    : T.UnsignedByteType;
  const mirror = new T.WebGLRenderTarget(480, 300, { type });
  const boards = new T.WebGLRenderTarget(384, 216, { type });
  const ambient = new T.HemisphereLight(0xd9f2ff, 0xa0a694, 1.13);
  const fill = new T.DirectionalLight(0xffe8c4, 0.45);
  const key = new T.DirectionalLight(0xfff1cb, 2);
  key.castShadow = true;
  key.shadow.mapSize.set(2048, 2048);
  key.shadow.bias = -0.00012;
  key.shadow.normalBias = 0.044;
  Object.assign(key.shadow.camera, { near: 1, far: 336 });
  scene.fog = new T.FogExp2(0xaec9dd, 0.003);
  scene.add(ambient, key, key.target, fill, fill.target);
  const lamps = [-2, 2].map((z) => {
    const light = new T.PointLight(0xff862c, 0, 8, 1.7);
    light.position.set(-9.74, 6.35, z);
    boat.add(light);
    return light;
  });
  assets.ripples.wrapS = assets.ripples.wrapT = T.RepeatWrapping;
  const up = vector(),
    point = vector(),
    temp = vector(),
    tint = new T.Color();
  const uniforms = {
    seconds: uniform(0),
    spin: uniform(0),
    sun: uniform(vector()),
    wx: uniform(new T.Vector4()),
    env: uniform(new T.Vector4()),
    hull: uniform(new T.Vector4()),
    enemyBoat: uniform(new T.Vector4()),
    region: uniform(new T.Vector4()),
    waveBase: uniform(new T.Vector2()),
    submerge: uniform(new T.Vector2()),
    swimmer: uniform(vector()),
    toShip: uniform(new T.Matrix4()),
    opening: uniform(0),
    camRight: uniform(vector()),
    camUp: uniform(vector()),
    camForward: uniform(vector()),
    mirrorMap: uniform(mirror.texture),
    boards: uniform(boards.texture),
    planeOrigin: uniform(new T.Vector4()),
    planeUp: uniform(up),
    ripples: uniform(assets.ripples),
    shelf: uniform(assets.shelf),
  };
  const glass = new Set(),
    mapped = new Set();
  scene.traverse((obj) => {
    if (obj.isLight) obj.layers.enable(1);
    if (!obj.isMesh || obj.userData.inside) return;
    const m = obj.material;
    if (m.name === "Glass") glass.add(m);
    if (m.roughnessMap) mapped.add(m);
  });
  // Reflections in the boards exclude the deck itself to avoid feedback.
  boat.traverse((obj) => {
    if (obj.isMesh && obj.material.name !== "Deck") obj.layers.enable(1);
  });
  for (const material of mapped) wetMaterial(material, uniforms);
  const skyMesh = horizon(uniforms),
    sea = ocean(uniforms),
    rain = precipitation();
  scene.add(sea, skyMesh, rain);

  function lighting(s, opt, camera, focus, dt) {
    const { clouds, rain: rainfall, snow, cyclone, fog, waves } = opt.climate;
    const { time, spin, ship, enemy, group } = s;
    const u = uniforms;
    const overview = opt.mode === 6 ? 0.12 : 1;
    const space = 78 / 169;
    sea.position.set(
      Math.round(camera.position.x / space) * space,
      0,
      Math.round(camera.position.z / space) * space,
    );
    u.region.value.set(
      group[0],
      group[1],
      cos(group[3]) / group[6],
      sin(group[3]) / group[6],
    );
    u.waveBase.value.set(s.origin[0], s.origin[1]);
    u.toShip.value.copy(boat.matrixWorld).invert();
    u.opening.value = s.lost ? 0 : s.hatch;
    u.hull.value.set(ship[0], ship[1], ship[3], s.wake);
    u.submerge.value.set(s.sink, s.enemySink);
    const swimmer = assets.models.Bori.matrixWorld.elements;
    u.swimmer.value.set(
      swimmer[12],
      -swimmer[14],
      s.passage === 2 ? 0.34 + s.moving * 0.58 : 0,
    );
    u.enemyBoat.value.set(enemy[0], enemy[1], enemy[3], 0);
    const angle = (opt.minutes / 720 - 0.5) * PI;
    const sun = u.sun.value
      .set(
        -cos(angle),
        -0.54 * sin(angle) + 0.615 * cos(angle),
        0.9 * sin(angle),
      )
      .normalize();
    const day = smoothstep(sun.z, -0.16, 0.22);
    const lightning = opt.reduced
      ? 0
      : rainfall * 0.54 * exp(-Math.pow((((time + 2.2) % 11.4) - 4.2) * 7, 2));
    u.wx.value.set(clouds, rainfall, snow, cyclone);
    u.env.value.set(day, fog * overview, lightning, waves);
    u.seconds.value = time;
    u.spin.value = spin;
    for (const m of glass) m.emissiveIntensity = 0.49 + 2.5 * (1 - day);
    for (const lamp of lamps) lamp.intensity = (1 - day) * 31;
    const dir = temp.copy(sun).multiplyScalar(day > 0.48 ? 1 : -1);
    dir.set(dir.x, Math.max(0.082, dir.z), -dir.y);
    key.target.position.copy(focus);
    key.position.copy(focus).addScaledVector(dir, 148);
    fill.position.copy(camera.position);
    fill.target.position.copy(focus);
    const lowSun =
      (1 - smoothstep(Math.abs(sun.z), 0.035, 0.29)) *
      (1 - smoothstep(clouds, 0.1, 0.86));
    renderer.toneMappingExposure = lerp(1.31, 1.03, day) * (1 - 0.18 * lowSun);
    fill.intensity = (opt.mode === 0 ? 0.17 + 0.55 * day : 0) + 0.23 * lowSun;
    key.intensity = lerp(0.83, 2.95, day) * (1 - clouds * 0.93) + lightning * 3;
    const warm = Math.max(0.94 * lowSun, exp(-Math.abs(sun.z) * 5));
    const golden = tint.set(0xfff2dd).lerp(orange, warm);
    key.color.set(0x769bff).lerp(golden, smoothstep(sun.z, -0.126, 0.048));
    ambient.color
      .set(0x6084ca)
      .lerp(tint.set(0xd3edff), day)
      .lerp(tint.set(0xb0cad6), clouds)
      .lerp(tint.set(0xd79389), lowSun);
    ambient.groundColor
      .set(0x55668a)
      .lerp(tint.set(0x96b9b2), day)
      .lerp(tint.set(0x74555c), lowSun);
    ambient.intensity =
      lerp(0.41, 1.62, day) *
        (1 - 0.38 * rainfall + 0.32 * snow) *
        (1 - 0.41 * lowSun) +
      lightning;
    scene.fog.color
      .set(0x1a304c)
      .lerp(tint.set(0xcde9fa), day)
      .lerp(tint.set(0x6e828d), 0.67 * rainfall * day)
      .lerp(tint.set(0xc98983), warm * day * (1 - clouds));
    scene.fog.density = (fog + 0.0027 * lowSun) * overview;
    const radius =
      opt.mode === 0 && !s.lost
        ? 16
        : opt.mode === 6
          ? 170
          : opt.mode < 3 || opt.mode >= 7
            ? 38
            : 56;
    Object.assign(key.shadow.camera, {
      left: -radius,
      right: radius,
      top: radius,
      bottom: -radius,
    });
    key.shadow.camera.updateProjectionMatrix();
    const drops = rain.material.uniforms;
    drops.wx.value.copy(u.wx.value);
    const speed = lerp(9 + 22 * cyclone, 2.45, snow);
    drops.drift.value.addScaledVector(
      temp.set(
        cos(0.52 - spin) * speed,
        -lerp(21, 2.9, snow),
        sin(0.52 - spin) * speed,
      ),
      dt,
    );
    drops.seconds.value = time;
    drops.spin.value = spin;
    drops.day.value = day;
  }
  const orange = new T.Color(0xff9440);

  function reflectDeck(camera, focus) {
    up.set(0, 1, 0).applyQuaternion(boat.quaternion);
    point.set(0, 2.04, 0).applyMatrix4(boat.matrixWorld);
    const plane = deckClip[0].setFromNormalAndCoplanarPoint(up, point);
    const distance = plane.distanceToPoint(camera.position);
    if (distance <= 0.1) return;
    boards.setSize(
      Math.min(512, Math.ceil(renderer.domElement.width * 0.42)),
      Math.min(768, Math.ceil(renderer.domElement.height * 0.42)),
    );
    deckCamera.copy(camera);
    deckCamera.layers.set(1);
    deckCamera.position.addScaledVector(up, -2 * distance);
    deckCamera.up
      .setFromMatrixColumn(camera.matrixWorld, 1)
      .reflect(up)
      .negate();
    deckCamera.lookAt(
      temp.copy(focus).addScaledVector(up, -2 * plane.distanceToPoint(focus)),
    );
    plane.constant -= 0.028;
    renderer.clippingPlanes = deckClip;
    renderer.setRenderTarget(boards);
    renderer.render(scene, deckCamera);
    uniforms.planeOrigin.value.set(point.x, -point.z, point.y, 1);
  }
  function render(s, opt, camera, focus, dt) {
    lighting(s, opt, camera, focus, dt);
    skyMesh.visible = sea.visible = rain.visible = fx.root.visible = false;
    hold.update(s, opt, uniforms.env.value.x);
    const scale = 0.5 / Math.tan((camera.fov * PI) / 360);
    const axis = (u, index, size) => {
      const v = u.value.setFromMatrixColumn(camera.matrixWorld, index);
      v.set(v.x, -v.z, v.y).multiplyScalar(size);
    };
    axis(uniforms.camRight, 0, scale / camera.aspect);
    axis(uniforms.camUp, 1, scale);
    axis(uniforms.camForward, 2, -1);
    uniforms.planeOrigin.value.w = 0;
    // Update shadows once for all three passes. Low quality uses only the analytic sky.
    renderer.shadowMap.autoUpdate = true;
    if (s.inside && opt.mode === 0) {
      renderer.toneMappingExposure = 1.2;
      ambient.intensity = 0.62;
      ambient.color.set(0xaccfee);
      ambient.groundColor.set(0x865534);
      fill.intensity = 0.17;
      key.intensity = 0.24;
      skyMesh.visible = true;
      hold.reflect(renderer, scene, camera, focus, opt.quality);
      renderer.render(scene, camera);
      return;
    }
    if (opt.quality > 0) {
      const size = opt.quality === 2 ? 0.48 : 0.32;
      mirror.setSize(
        Math.max(1, Math.floor(renderer.domElement.width * size)),
        Math.max(1, Math.floor(renderer.domElement.height * size)),
      );
      mirrorCamera.copy(camera);
      mirrorCamera.position.y *= -1;
      mirrorCamera.lookAt(focus.x, -focus.y, focus.z);
      renderer.clippingPlanes = seaClip;
      renderer.setRenderTarget(mirror);
      renderer.render(scene, mirrorCamera);
      renderer.shadowMap.autoUpdate = false;
      if (opt.mode === 0 && !s.lost && opt.quality === 2)
        reflectDeck(camera, focus);
    } else {
      renderer.setRenderTarget(mirror);
      renderer.clear();
    }
    renderer.clippingPlanes = [];
    renderer.setRenderTarget(null);
    skyMesh.visible = sea.visible = fx.root.visible = true;
    rain.visible = opt.climate.rain + opt.climate.snow > 0.01;
    if (opt.mode === 8 && post && opt.quality > 0) post(scene, camera, focus);
    else renderer.render(scene, camera);
  }
  return render;
}
