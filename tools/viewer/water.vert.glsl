void main(){
    // Snap the dense part of the grid around the vessel. Waves stay in world space.
    vec2 p=vec2(position.x+modelMatrix[3].x,-position.z-modelMatrix[3].z);
    float z=OA_swell(p-waveBase,seconds,spin,env.w).z;
    coord=vec3(p,z);
    gl_Position=projectionMatrix*modelViewMatrix*vec4(position.x,z,position.z,1.);
}
