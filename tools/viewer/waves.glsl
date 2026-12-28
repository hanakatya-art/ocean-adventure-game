// Phase speed follows the deep-water dispersion law. Second harmonic sharpens crests.
vec3 OA_swell(vec2 p, float seconds, float spin, float strength) {
    float c = cos(spin);
    float s = sin(spin);
    vec2 q = vec2(c*p.x+s*p.y,-s*p.x+c*p.y);
    vec3 wave = vec3(0.,0.,0.);
    // For each wave: height and two exact partial derivatives.
    #define SWELL(X,Y,A,K,W,F) {float a=(X*q.x+Y*q.y)*K-W*seconds+F; float m=sin(a); wave.z += A*(m+.22*m*m-.11); wave.xy += vec2(X,Y)*(A*K*cos(a)*(1.+.44*m));}
    SWELL_LIST
    #undef SWELL
    return strength * vec3(c*wave.x-s*wave.y,s*wave.x+c*wave.y,wave.z);
}
