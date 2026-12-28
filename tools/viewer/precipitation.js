import * as T from "three";
export function precipitation() {
  const geometry = new T.InstancedBufferGeometry();
  geometry.setAttribute(
    "position",
    new T.Float32BufferAttribute([-1, -1, 0, 1, -1, 0, -1, 1, 0, 1, 1, 0], 3),
  );
  geometry.setIndex([0, 1, 2, 2, 1, 3]);
  const random = T.MathUtils.seededRandom;
  random(557);
  geometry.setAttribute(
    "seed",
    new T.InstancedBufferAttribute(
      Float32Array.from(
        {
          length: 4 * 6500,
        },
        () => random(),
      ),
      4,
    ),
  );
  geometry.instanceCount = 6500;
  const material = new T.ShaderMaterial({
    transparent: true,
    depthWrite: false,
    side: T.DoubleSide,
    uniforms: {
      seconds: {
        value: 0,
      },
      drift: {
        value: new T.Vector3(),
      },
      wx: {
        value: new T.Vector4(),
      },
      day: {
        value: 0,
      },
      spin: {
        value: 0,
      },
    },
    vertexShader: `
    attribute vec4 seed;
    varying vec2 v;
    varying float strength;
    uniform float seconds,day,spin;
    uniform vec3 drift;
    uniform vec4 wx;
    void main(){
        float flake=wx.z;
        float t=seconds*(.76+.37*seed.w);
        vec3 p=seed.xyz*vec3(40.,25.,40.);
        float wind=mix(9.+22.*wx.w,2.45,flake);
        vec3 velocity=vec3(cos(.52-spin)*wind,-mix(21.,2.9,flake),sin(.52-spin)*wind);
        p+=drift*(.76+.37*seed.w);
        p.x+=flake*1.6*sin(t*1.52+seed.x*53.);
        p.z+=flake*.55*cos(t*1.45+seed.y*75.);
        p=mod(p-cameraPosition,vec3(40.,25.,40.))-vec3(20.,12.5,20.);
        float dist=length(p);
        v=position.xy;
        vec4 view=viewMatrix*vec4(p+cameraPosition,1.);
        vec2 incline=normalize((viewMatrix*vec4(velocity,0.)).xy+vec2(.00001));
        vec2 axis=vec2(-incline.y,incline.x);
        float size=(.5+.8*seed.w);
        view.xy+=size*(axis*v.x*mix(.013,.041,flake)+incline*v.y*mix(.42,.047,flake));
        gl_Position=projectionMatrix*view;
        strength=max(wx.y,wx.z)*(.47+.53*day)*(.53+.46*flake)*
          smoothstep(1.2,3.2,dist)*(1.-smoothstep(12.,20.,dist))*smoothstep(-.1,.2,p.y+cameraPosition.y);
    }`,
    fragmentShader: `
    varying vec2 v;
    varying float strength;
    void main(){
      gl_FragColor=vec4(.86,.95,1.,strength*(1.-smoothstep(.03,1.,dot(v,v))));
      #include <colorspace_fragment>
    }`,
  });
  material.forceSinglePass = true;
  const rain = new T.Mesh(geometry, material);
  rain.frustumCulled = false;
  return rain;
}
