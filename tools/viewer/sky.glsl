// XYZ in metres, Z up. Colours are linear until the display transform.
uniform float seconds, sunUp, clouds, lightning, cyclone, mist, sunset, windSpin;
uniform vec3 sun, horizon, zenith, sunTint;
uniform sampler2D ripples;
float sat(float n){return clamp(n,0.,1.);}
float cloudNoise(vec2 p){
 return texture2D(ripples,p).b;
}
vec3 atmosphere(vec3 d, bool detail) {
 float h=max(.0,d.z);
 float ca=max(dot(d,sun),0.);
 float fall=pow(1.-sat(h),4.8);
 vec3 sky=mix(zenith,horizon,fall);
 float energy=(1.-.91*clouds)*smoothstep(-.145,.0,sun.z);
 sky+=sunTint*energy*(.34*pow(ca,17.)+1.9*pow(ca,204.)+6.0*pow(ca,1290.));
 if(detail){
   vec2 wind=vec2(cos(windSpin-.52),sin(windSpin-.52));
   vec2 uv=d.xy/(.16+h);
   uv+=.42*cyclone*vec2(-uv.y,uv.x)*length(uv);
   vec2 p=uv*.18-wind*seconds*.0026*(1.+clouds*2.);
   float n=cloudNoise(p)*.65+cloudNoise(p*2.31+vec2(.5,0.))*.23+cloudNoise(p*5.1)*.12;
   float cumulus=smoothstep(.59-clouds*.45,.82-clouds*.34,n)*smoothstep(.005,.19,h);
   vec3 cloudLight=mix(zenith*.43,horizon*vec3(1.31,1.25,1.26),.64-clouds*.34);
   cloudLight+=sunTint*pow(ca,5.)*.63*(1.-clouds)+vec3(.54,.54,.52)*(sunUp*.96+.06)*sat(1.-n);
   sky=mix(sky,cloudLight,cumulus);
   if(sunUp<.41){
      vec2 starCoord=d.xy/(.75+h)*421.;
      vec2 id=floor(starCoord);
      float a=fract(sin(dot(id,vec2(31.41,73.47)))*12514.5);
      float b=length(fract(starCoord)-.5);
      sky+=max(.0,1.-sunUp*3.)*step(.993,a)*(1.-smoothstep(.038,.23,b))*(1.-cumulus)*.72*smoothstep(.0,.27,h);
   }
 }
 float sunAngle=length(d-sun);
 float disc=1.-smoothstep(.014+.018*sunset,.0156+.018*sunset,sunAngle);
 sky+=disc*energy*vec3(25.,21.,14.);
 float moon=max(dot(d,-sun),0.);
 sky+=vec3(.68,.78,1.)*(pow(moon,147.)*.075+1.88*smoothstep(.99989,.99993,moon))*(1.-sunUp)*(1.-clouds);
 return max(vec3(0.),sky)+lightning*vec3(.6,.76,1.);
}
