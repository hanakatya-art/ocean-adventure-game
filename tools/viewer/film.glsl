// Reflection of real deck furniture in a thin layer of water. The second
// camera mirrors the player view about the rolling, pitching main deck.
// Alpha is coverage in WebGL and inverse coverage in Unreal's HDR capture.
vec3 OA_film(vec3 P, vec3 V, vec3 N, vec3 coat, float relief,
               vec3 sun, vec4 weather, vec4 env, float seconds,
               vec4 planeOrigin, vec3 planeUp, vec3 camRight, vec3 camUp, vec3 camForward,
               sampler2D boards, float openGL) {
    if (planeOrigin.w < .5) return vec3(0.,0.,0.);
    vec3 offset = P-planeOrigin.xyz;
    float valid = (1.-smoothstep(.055,.35,abs(dot(offset,planeUp))))*
                  (1.-smoothstep(8.,12.,length(offset)));
    float pools = 1.-smoothstep(.46,.93,relief);
    float coverage = coat.z*(.31+.69*pools);
    vec3 slope = N-dot(N,planeUp)*planeUp;
    float invZ = 1./max(.01,-dot(V,camForward));
    vec2 uv = .5+vec2(-dot(V,camRight),dot(V,camUp))*invZ;
    vec2 ripple = vec2(dot(slope,camRight),dot(slope,camForward));
    // Faint, expanding rings from raindrops, independent phases in each cell.
    vec2 cells = offset.xy*3.26;
    vec2 cell = floor(cells);
    float seed = OA_hash21(cell);
    float age = fract(seed*11.+seconds*(1.8+.7*seed));
    vec2 delta = fract(cells)-.38-.24*vec2(seed,OA_hash21(cell-1.));
    float ring = (length(delta)-age*.33)*58.;
    ripple += weather.y*.53*delta*(1.-age)*ring*exp(-.42*ring*ring);
    uv += ripple*(.076-.044*coverage);
    uv.y = mix(1.-uv.y,uv.y,openGL);
    vec4 rig = texture(boards,uv);
    float opacity = clamp(mix(1.-rig.a,rig.a,openGL),0.,1.);
    vec3 sky = OA_horizon(sun,weather,env);
    vec3 reflected = mix(sky*.87,rig.rgb,opacity);
    float grazing = pow(1.-clamp(dot(V,N),0.,1.),3.5);
    return valid*coverage*(.113+.73*grazing)*reflected;
}
