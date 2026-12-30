uniform float clock;
uniform float swell;
uniform float depth;
varying vec3 surfacePoint;
varying vec2 local;
varying vec4 reflected;
uniform mat4 reflectMatrix;
void main() {
  local = vec2(position.x,-position.z);
  vec3 p = position;
  float chop = .44*sin(4.5*local.x+3.8*clock+sin(2.*local.y)) +
     .38*sin(5.8*local.y - clock*2.9 + 2.1*local.x) + .18*sin(9.*local.y + clock*5.2);
  p.y += swell * min(.04,depth*.34)*chop;
  vec4 world = modelMatrix*vec4(p,1.);
  surfacePoint = world.xyz;
  reflected = reflectMatrix*world;
  gl_Position = projectionMatrix*viewMatrix*world;
}
