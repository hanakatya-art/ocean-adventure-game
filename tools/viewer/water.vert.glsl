uniform vec2 waveBase;
uniform float seconds,windSpin,amplitude;
varying vec3 oceanP;
varying vec2 surfaceSlope;
varying float crest;
vec3 waves(vec2 v){
 vec2 axis=vec2(cos(windSpin),sin(windSpin));
 vec2 p=vec2(dot(v,axis),dot(v,vec2(-axis.y,axis.x)));
 vec3 w=vec3(0.);
 float theta,h;
 #define SWELL(X,Y,A,K,W,F) theta=dot(vec2(X,Y),p)*K-W*seconds+F;h=sin(theta);w.z+=A*(h+.22*h*h-.11);w.xy+=vec2(X,Y)*(A*K*cos(theta)*(1.+.44*h));
 SWELL_LIST
 #undef SWELL
 w.xy=vec2(axis.x*w.x-axis.y*w.y,axis.y*w.x+axis.x*w.y);
 return w;
}
void main(){
 vec2 world=vec2(position.x+modelMatrix[3].x,-position.z-modelMatrix[3].z);
 vec3 wave=waves(world-waveBase);
 float distanceFromCamera=length(world-vec2(cameraPosition.x,-cameraPosition.z));
 float reduction=1.-.87*smoothstep(124.,784.,distanceFromCamera);
 wave*=amplitude*reduction;
 crest=wave.z;
 surfaceSlope=wave.xy;
 oceanP=vec3(world,wave.z);
 gl_Position=projectionMatrix*modelViewMatrix*vec4(position.x,wave.z,position.z,1.);
}
