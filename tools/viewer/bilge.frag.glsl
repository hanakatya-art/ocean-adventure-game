uniform float clock;
uniform float depth;
uniform float swell;
uniform float mirrorStrength;
uniform sampler2D ripples;
uniform sampler2D reflection;
uniform vec2 stepAt;
uniform float movement;
uniform vec3 splashes[10];
varying vec3 surfacePoint;
varying vec2 local;
varying vec4 reflected;
void main() {
  vec2 a = texture2D(ripples,local*.118+vec2(.033,-.015)*clock).rg;
  vec2 b = texture2D(ripples,local.yx*.241+vec2(-.051,-.02)*clock).gr;
  vec2 chop = (a+b-1.) * swell*.33;
  chop+=vec2(cos(local.y*7.+clock*2.5),sin(local.x*5.-clock*1.7))*.058;
  float foam=0.;
  for(int i=0;i<10;i++){
    if(splashes[i].z<=0.)continue;
    vec2 d=local-splashes[i].xy;
    float r=length(d);
    float q=exp(-4.7*r)*splashes[i].z;
    chop += d/max(r,.005)*q*.75*cos(27.*r-clock*16.);
    foam+=q*(.13+.72*a.r+.58*b.g+.24*sin(r*36.-clock*17.+9.*a.r));
  }
  vec2 foot=local-stepAt;
  float len=length(foot);
  float wake=exp(-3.*abs(len-.29))*movement;
  chop+=foot/max(len,.05)*wake*.22*cos(len*21.-clock*10.);
  foam+=wake*.24*max(0.,sin(len*21.-clock*10.));
  vec3 eye=normalize(cameraPosition-surfacePoint);
  float grazing=pow(1.-min(1.,abs(eye.y)),3.);
  vec2 uv=reflected.xy/max(.001,reflected.w)*.5+.5;
  vec3 room=texture2D(reflection, clamp(uv+chop*.094,vec2(.003),vec2(.997))).rgb;
  vec3 color=mix(vec3(.023,.105,.125),vec3(.002,.034,.046),smoothstep(.0,.88,depth));
  color+=room*mirrorStrength*(.39+.60*grazing)+vec3(.055,.119,.14)*grazing;
  color+=vec3(.04,.13,.14)*max(0.,dot(chop,vec2(.35,.66)));
  color+=vec3(.52,.58,.56)*pow(max(0.,1.-length(chop+eye.xz*.26)),39.)*.33;
  color=mix(color,vec3(.75,.98,.98),clamp(foam,0.,.9));
  gl_FragColor=vec4(color,clamp(.39+.39*smoothstep(0.,.66,depth)+.3*grazing+foam,.2,1.));
  #include <tonemapping_fragment>
  #include <colorspace_fragment>
}
