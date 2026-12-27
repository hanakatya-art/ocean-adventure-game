import * as T from "three";
import skySource from "./sky.glsl";
import waves from "./water.vert.glsl";
import seaSource from "./water.frag.glsl";
const { clamp, smoothstep } = T.MathUtils;
const c = (r, g, b) => new T.Color(r, g, b);
const uniform = (v) => ({ value: v });
// Non-uniform grid is dense around the camera and follows it as it sails.
function surface() {
  const n = 288,
    geo = new T.PlaneGeometry(2, 2, n, n),
    p = geo.attributes.position;
  const edge = (t) => 69 * t + 2880 * t ** 9;
  for (let i = 0; i < p.count; i++)
    p.setXYZ(i, edge(p.getX(i)), 0, -edge(p.getY(i)));
  return geo;
}
export function environment(scene, assets, renderer) {
  const { ripples, shelf } = assets;
  ripples.wrapS = ripples.wrapT = T.RepeatWrapping;
  const mirror = new T.PerspectiveCamera(),
    target = new T.WebGLRenderTarget(1, 1, {
      type: renderer.extensions.has("EXT_color_buffer_float")
        ? T.HalfFloatType
        : T.UnsignedByteType,
    });
  const uniforms = {
    seconds: uniform(0),
    sunUp: uniform(1),
    clouds: uniform(0),
    lightning: uniform(0),
    cyclone: uniform(0),
    mist: uniform(0),
    sunset: uniform(0),
    windSpin: uniform(0),
    horizon: uniform(c(0.6, 0.81, 0.92)),
    zenith: uniform(c(0.063, 0.269, 0.454)),
    sunTint: uniform(c(1, 0.96, 0.82)),
    sun: uniform(new T.Vector3()),
    ripples: uniform(ripples),
    reef: uniform(shelf),
    reflection: uniform(target.texture),
    mirrorView: uniform(new T.Matrix4()),
    useReflection: uniform(1),
    waveBase: uniform(new T.Vector2()),
    amplitude: uniform(0.64),
    wakePower: uniform(0),
    vessel: uniform(new T.Vector4()),
    corsair: uniform(new T.Vector4()),
    region: uniform(new T.Vector4()),
  };
  const water = new T.Mesh(
    surface(),
    new T.ShaderMaterial({
      uniforms,
      vertexShader: waves.replace("SWELL_LIST", SEA_DATA.swells),
      fragmentShader: skySource + seaSource,
      side: T.DoubleSide,
    }),
  );
  const sky = new T.Mesh(
    new T.SphereGeometry(2870, 38, 22),
    new T.ShaderMaterial({
      uniforms,
      side: T.BackSide,
      depthWrite: false,
      vertexShader:
        "varying vec3 heading;void main(){heading=vec3(position.x,-position.z,position.y);gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}",
      fragmentShader:
        skySource +
        "\nvarying vec3 heading;void main(){gl_FragColor=vec4(atmosphere(normalize(heading),true),1.);\n#include <tonemapping_fragment>\n#include <colorspace_fragment>\n}",
    }),
  );
  water.frustumCulled = sky.frustumCulled = false;
  sky.renderOrder = 10;
  const hemi = new T.HemisphereLight(0xb3dcff, 0xffddb4, 1.57);
  const key = new T.DirectionalLight(0xffedd2, 3.16);
  key.castShadow = true;
  const shadow = key.shadow;
  shadow.mapSize.set(2048, 2048);
  Object.assign(shadow.camera, {
    near: 1,
    far: 149,
    left: -24,
    right: 24,
    bottom: -24,
    top: 24,
  });
  shadow.camera.updateProjectionMatrix();
  shadow.bias = -0.00018;
  shadow.normalBias = 0.016;
  shadow.radius = 2;
  scene.fog = new T.FogExp2(0x76aac8, 0.002);
  scene.add(water, sky, hemi, key, key.target);
  const plane = new T.Plane(new T.Vector3(0, 1, 0), 0.13);
  const dir = new T.Vector3();
  const skyDusk = c(1.61, 0.55, 0.224),
    skyDay = c(0.81, 1.12, 1.33),
    skyNight = c(0.023, 0.043, 0.089);
  const upNight = c(0.003, 0.006, 0.021),
    upDay = c(0.056, 0.282, 0.56),
    upDusk = c(0.26, 0.099, 0.084);
  const pale = c(1, 0.926, 0.754),
    gold = c(1, 0.457, 0.122);
  function basis(dest, q, scale = 1) {
    dest.value.set(q[0], q[1], Math.cos(q[3]) / scale, Math.sin(q[3]) / scale);
  }
  function update(s, camera, climate, minutes) {
    const u = uniforms;
    const angle = (minutes / 720 - 0.5) * Math.PI;
    const sun = u.sun.value
      .set(
        -Math.cos(angle),
        -0.54 * Math.sin(angle) + 0.615 * Math.cos(angle),
        0.9 * Math.sin(angle),
      )
      .normalize();
    const day = smoothstep(sun.z, -0.16, 0.245),
      dusk =
        (1 - smoothstep(Math.abs(sun.z), 0.012, 0.396)) *
        smoothstep(sun.z, -0.19, 0.022);
    const clouds = climate.clouds;
    const flash =
      climate.rain > 0.31
        ? climate.rain *
          Math.max(0, Math.sin(s.time * 0.52 - 0.6)) ** 390 *
          Math.max(0, Math.cos(42 * s.time))
        : 0;
    u.seconds.value = s.time;
    u.sunUp.value = day;
    u.sunset.value = dusk;
    u.clouds.value = clouds;
    u.cyclone.value = climate.cyclone;
    u.windSpin.value = s.spin;
    u.lightning.value = flash;
    u.mist.value = climate.fog;
    u.horizon.value
      .copy(skyNight)
      .lerp(skyDay, day)
      .lerp(skyDusk, dusk)
      .lerp(c(0.285, 0.358, 0.406).multiplyScalar(0.1 + 0.9 * day), clouds);
    u.zenith.value
      .copy(upNight)
      .lerp(upDay, day)
      .lerp(upDusk, dusk)
      .lerp(c(0.098, 0.147, 0.189).multiplyScalar(0.13 + 0.87 * day), clouds);
    u.sunTint.value.copy(pale).lerp(gold, dusk);
    u.waveBase.value.set(s.origin[0], s.origin[1]);
    u.amplitude.value = climate.waves;
    u.wakePower.value = clamp(s.wake / 6, 0, 1);
    basis(u.vessel, s.ship);
    basis(u.corsair, s.enemy);
    basis(u.region, s.group, s.group[6]);
    scene.fog.color.copy(u.horizon.value);
    scene.fog.density = climate.fog;
    hemi.color
      .setRGB(0.61, 0.795, 1)
      .lerp(c(0.68, 0.352, 0.26), dusk * 0.81)
      .lerp(c(0.16, 0.31, 0.65), 1 - day);
    hemi.groundColor
      .setRGB(0.55, 0.424, 0.316)
      .lerp(c(0.057, 0.104, 0.191), 1 - day);
    hemi.intensity = (0.66 + 1.23 * day) * (1 - 0.34 * clouds) + flash * 2.82;
    const moon = sun.z < -0.05;
    key.color.copy(moon ? c(0.35, 0.565, 1) : u.sunTint.value);
    key.intensity =
      (moon ? 0.61 : 2.9 + 0.53 * day) * (1 - 0.84 * clouds) + flash * 2.16;
    key.target.position.set(s.ship[0], 4, -s.ship[1]);
    dir
      .set(sun.x, Math.max(0.072, Math.abs(sun.z)) * (moon ? -1 : 1), -sun.y)
      .normalize();
    key.position
      .copy(key.target.position)
      .addScaledVector(dir, moon ? -76 : 76);
    sky.position.copy(camera.position);
    const stride = 69 / 144;
    water.position.set(
      Math.round(camera.position.x / stride) * stride,
      0,
      Math.round(camera.position.z / stride) * stride,
    );
    return { day, dusk, flash };
  }
  function reflect(camera, quality) {
    const show = quality > 0 && camera.position.y < 205;
    uniforms.useReflection.value = show ? 1 : 0;
    if (!show) return;
    target.setSize(
      Math.min(1100, Math.ceil(renderer.domElement.width * 0.51)),
      Math.min(840, Math.ceil(renderer.domElement.height * 0.51)),
    );
    mirror.position.copy(camera.position);
    mirror.position.y *= -1;
    camera.getWorldDirection(dir);
    dir.y *= -1;
    mirror.lookAt(dir.add(mirror.position));
    mirror.projectionMatrix.copy(camera.projectionMatrix);
    mirror.projectionMatrixInverse.copy(camera.projectionMatrixInverse);
    mirror.updateMatrixWorld();
    uniforms.mirrorView.value.multiplyMatrices(
      mirror.projectionMatrix,
      mirror.matrixWorldInverse,
    );
    sky.visible = water.visible = false;
    renderer.clippingPlanes = [plane];
    renderer.setRenderTarget(target);
    renderer.render(scene, mirror);
    renderer.setRenderTarget(null);
    renderer.clippingPlanes = [];
    sky.visible = water.visible = true;
  }
  return { update, reflect };
}
