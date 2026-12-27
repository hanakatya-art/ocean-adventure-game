uniform sampler2D reef, reflection;
uniform mat4 mirrorView;
uniform vec4 vessel, corsair, region;
uniform float wakePower, amplitude, useReflection;
varying vec3 oceanP;
varying vec2 surfaceSlope;
varying float crest;
vec2 local(vec2 p,vec4 basis) {
 vec2 v=p-basis.xy;
 return vec2(dot(v,basis.zw),dot(v,vec2(-basis.w,basis.z)));
}
float hullDistance(vec2 q) {
 q.x-=.34;
 return (length(q*vec2(.302,1.)) - 3.09);
}
float trail(vec2 p,float flow,float r) {
 vec2 q=vec2(8.8-p.x,abs(p.y));
 float behind=smoothstep(.0,10.,q.x)*(1.-smoothstep(18.,75.,q.x));
 float keel=1.-smoothstep(1.,5.+.05*q.x,q.y);
 float bow=abs(q.y-.273*q.x-1.09+r*1.1);
 float froth=smoothstep(-.38,.95,r+sin(q.x*2.+seconds*2.8)*.19);
 return behind*flow*froth*(.76*keel+.56*(1.-smoothstep(.0,1.1+.034*q.x,bow)));
}
void main(){
 vec3 eye=vec3(cameraPosition.x,-cameraPosition.z,cameraPosition.y);
 vec3 toEye=eye-oceanP;
 float d=length(toEye);
 vec3 v=toEye/d;
 vec2 p=oceanP.xy;
 vec2 breeze=vec2(cos(windSpin-.52),sin(windSpin-.52));
 float t=seconds*(1.+clouds*.64);
 vec3 a=texture2D(ripples,p*.084-breeze*(.024*t)).xyz*2.-1.;
 vec3 b=texture2D(ripples,p.yx*.263-breeze.yx*(.053*t)).yxz*2.-1.;
 vec3 c=texture2D(ripples,p*.973-vec2(.16,-.108)*t).xyz*2.-1.;
 float close=1.-smoothstep(31.,218.,d);
 float chop=1.+clouds*.69;
 vec2 verySmall=c.xy*.064*close;
 vec2 slope=(a.xy*.205+b.xy*.123+verySmall)*chop;
 vec3 normal=normalize(vec3(-surfaceSlope+slope,1.));
 float facing=sat(dot(normal,v));
 vec3 ray=reflect(-v,normal);
 ray.z=abs(ray.z);
 vec3 sky=atmosphere(ray,false);
 float nr=abs(normal.z);
 float glancing=pow(1.-facing,4.65);
 float fresnel=mix(.032,1.,glancing);
 vec2 coastUv=local(p,region)/512.+.5;
 vec3 bottom=texture2D(reef,coastUv).rgb;
 vec3 abyss=mix(vec3(.006,.097,.143),vec3(.017,.076,.105),clouds);
 vec3 lagoon=mix(vec3(.014,.334,.306),vec3(.102,.222,.20),clouds);
 float depthMix=sat(bottom.r*.88+bottom.b*.19+bottom.r*a.b*.11);
 vec3 water=mix(abyss,lagoon,depthMix);
 float shadow=smoothstep(-.66,.62,crest);
 float back=pow(max(0.,dot(-v,sun)),5.);
 water+=vec3(.01,.108,.119)*shadow*(.26+.71*back);
 water*=mix(vec3(.035,.074,.16),vec3(1.),sunUp)*mix(1.,.54,clouds);
 water*=.68+.43*sat(dot(normal,sun))+.16*shadow;
 water*=mix(vec3(1.),vec3(1.28,.58,.4),sunset);
 vec2 ship=local(p,vessel);
 vec2 foe=local(p,corsair);
 float hull=min(hullDistance(ship),hullDistance(foe));
 float shade=1.-smoothstep(0.,3.63,hull);
 water*=1.-shade*.58;
 vec3 light=normalize(mix(-sun,sun,step(-.05,sun.z)));
 vec3 halfVec=normalize(v+light);
 float nh=sat(dot(normal,halfVec));
 float rough=.0033+.018*clouds+.016*(1.-close);
 float denom=1.+(rough-1.)*nh*nh;
 float glint=rough/max(.00004,denom*denom);
 float sunlight=smoothstep(-.05,.085,sun.z)*(1.-clouds*.93);
 vec3 glimmer=(sunTint*sunlight+vec3(.22,.29,.41)*(1.-sunUp)*(1.-.91*clouds))*
 (glint*.081+pow(nh,59.)*.21)*(.28+glancing*1.97);
 if(useReflection>.5) {
   vec4 rp=mirrorView*vec4(oceanP.x,0.,-oceanP.y,1.);
   vec2 uv=rp.xy/rp.w*.5+.5;
   uv+=normal.xy*vec2(.038,.123)*(1.-.63*shade);
   uv.y-=crest*.006;
   if(rp.w>0.&&all(greaterThan(uv,vec2(0.)))&&all(lessThan(uv,vec2(1.)))){
    vec4 bounced=texture2D(reflection,uv);
    float power=sat(bounced.a);
    vec3 colour=bounced.rgb/max(.001,power);
    sky=mix(sky,colour,power);
    glimmer*=1.-power;
    water=mix(water,colour,power*.19);
   }
 }
 vec3 result=mix(water,sky,fresnel)+glimmer;
 float wash=a.b+.43*b.b+.225*c.b;
 float foam=bottom.g*smoothstep(.16,.78,.75*bottom.g+.58*wash+.2*sin(21.*bottom.g+seconds*1.65));
 foam+=smoothstep(.79,1.39,crest/max(.6,amplitude)+.22*wash)*sat(.24*amplitude);
 foam+=(1.-smoothstep(-.2,.71,hull))*smoothstep(-.44,.85,wash)*(.51+.46*wakePower);
 foam+=trail(ship,wakePower,wash);
 vec3 spray=vec3(.72,.81,.79)*(.085+.92*sunUp)*mix(1.,.51,clouds);
 result=mix(result,spray,sat(foam));
 result+=vec3(.16,.22,.32)*lightning;
 float haze=1.-exp(-mist*mist*d*d);
 vec3 farSky=mix(horizon,atmosphere(normalize(vec3(-v.xy,.0001)),false),.26);
 gl_FragColor=vec4(mix(result,farSky,haze),1.);
 #include <tonemapping_fragment>
 #include <colorspace_fragment>
}
