import * as T from "three";
import { FullScreenQuad } from "three/addons/postprocessing/Pass.js";

// Quarter-size bloom and depth-of-field for the original sunset camera.
export function cinematic(renderer) {
  if (!renderer.extensions.has("EXT_color_buffer_float")) return null;
  const gl = renderer.getContext();
  const formats = gl.getInternalformatParameter(
    gl.RENDERBUFFER,
    gl.RGBA16F,
    gl.SAMPLES,
  );
  const samples = formats.includes(4) ? 4 : formats.includes(2) ? 2 : 0;
  const target = new T.WebGLRenderTarget(1, 1, {
    type: T.HalfFloatType,
    samples,
    depthTexture: new T.DepthTexture(1, 1, T.UnsignedIntType),
  });
  const blur = [0, 1].map(
    () =>
      new T.WebGLRenderTarget(1, 1, {
        type: T.HalfFloatType,
        depthBuffer: false,
      }),
  );
  const uniforms = {
    source: {
      value: target.texture,
    },
    depthMap: {
      value: target.depthTexture,
    },
    glow: {
      value: blur[0].texture,
    },
    pixel: {
      value: new T.Vector2(),
    },
    planes: {
      value: new T.Vector3(),
    },
    direction: {
      value: new T.Vector2(),
    },
  };
  const pass = (shader, toneMapped = false) =>
    new T.ShaderMaterial({
      uniforms,
      depthWrite: false,
      depthTest: false,
      toneMapped,
      vertexShader:
        "varying vec2 v; void main(){v=uv;gl_Position=vec4(position.xy,0.,1.);}",
      fragmentShader: `
      varying vec2 v;
      uniform sampler2D source,depthMap,glow;
      uniform vec2 pixel,direction;
      uniform vec3 planes;
      ${shader}`,
    });
  const highlights = pass(`
    vec3 pointAt(vec2 uv){
      vec3 c = texture2D(source,uv).rgb;
      float peak = max(max(c.x,c.y),c.z);
      return min(vec3(11.),c)*smoothstep(.86,2.16,peak);
    }
    void main(){
      vec2 d = pixel*.96;
      gl_FragColor=vec4(.25*(pointAt(v-d)+pointAt(v+d)+pointAt(v+vec2(d.x,-d.y))+pointAt(v+vec2(-d.x,d.y))),1.);
    }`);
  const smooth = pass(`
    void main(){
      vec3 sum = texture2D(glow,v).rgb*.227027;
      vec2 a = direction*1.384615;
      vec2 b = direction*3.230769;
      sum += .316216*(texture2D(glow,v+a).rgb+texture2D(glow,v-a).rgb);
      sum += .070270*(texture2D(glow,v+b).rgb+texture2D(glow,v-b).rgb);
      gl_FragColor=vec4(sum,1.);
    }`);
  const finish = pass(
    `
    void main(){
      float d = texture2D(depthMap,v).r;
      float distanceToEye = planes.x*planes.y/(planes.y-d*(planes.y-planes.x));
      // Estimate the circle of confusion from the actual near field. Keep
      // silhouettes, rigging, the horizon and controls free from the blur.
      float radius = clamp(.135*(1./max(.01,distanceToEye)-1./planes.z),0.,.012)/pixel.y;
      vec3 raw = texture2D(source,v).rgb;
      if(radius>.68){
        vec2 ray = vec2(.7071,-.7071);
        vec3 sum = raw;
        float weights = 1.;
        for(int i=0; i<28; i++){
          ray = mat2(-.73737,.67549,-.67549,-.73737)*ray;
          vec2 tap = v+ray*pixel*radius*sqrt((float(i)+.48)/28.);
          vec3 rgb = texture2D(source,tap).rgb;
          float w = 1.+.17*min(6.,max(max(rgb.x,rgb.y),rgb.z));
          sum += w*rgb;
          weights += w;
        }
        raw=mix(raw,sum/weights,.92*smoothstep(.68,2.3,radius));
      }
      vec3 light = texture2D(glow,v).rgb;
      vec2 edge = v-.5;
      float aperture = 1.-.32*dot(edge,edge);
      gl_FragColor=vec4((raw+.238*light*vec3(1.,.89,.71))*aperture,1.);
      #include <tonemapping_fragment>
      #include <colorspace_fragment>
    }`,
    true,
  );
  const quad = new FullScreenQuad(highlights);
  const draw = (material, dest) => {
    renderer.setRenderTarget(dest);
    quad.material = material;
    quad.render(renderer);
  };
  return (scene, camera, focus) => {
    const { width, height } = renderer.domElement;
    const ratio = Math.min(1, Math.sqrt(21e5 / (width * height)));
    const w = Math.ceil(width * ratio);
    const h = Math.ceil(height * ratio);
    target.setSize(w, h);
    for (const target of blur)
      target.setSize(Math.ceil(w / 4), Math.ceil(h / 4));
    uniforms.planes.value.set(
      camera.near,
      camera.far,
      Math.max(6, camera.position.distanceTo(focus) * 0.6),
    );
    uniforms.pixel.value.set(1 / w, 1 / h);
    renderer.setRenderTarget(target);
    renderer.render(scene, camera);
    draw(highlights, blur[0]);
    const spread = Math.max(1, h / 580);
    uniforms.glow.value = blur[0].texture;
    uniforms.direction.value.set(spread / blur[0].width, 0);
    draw(smooth, blur[1]);
    uniforms.glow.value = blur[1].texture;
    uniforms.direction.value.set(0, spread / blur[0].height);
    smooth.uniformsNeedUpdate = true;
    draw(smooth, blur[0]);
    uniforms.glow.value = blur[0].texture;
    draw(finish, null);
  };
}
