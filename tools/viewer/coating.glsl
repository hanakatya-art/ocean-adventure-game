// All inputs use linear light, metres above sea level and a Z-up normal.
// profile = rain response, splash/tide response, existing water film or varnish.
// Result   = physical roughness, diffuse multiplier, wet coverage.
vec3 OA_coating(float height, float detail, float baseRough, vec3 profile, vec4 weather) {
    float pools = 1.-smoothstep(.41,.91,detail);
    float spray = 1.-smoothstep(.11,1.06+.74*weather.w+.22*weather.y,height+.27*(detail-.64));
    float rain = profile.x*clamp(1.22*weather.y+.28*weather.z,0.,1.);
    float wet = max(profile.y*spray,profile.z*(.24+.76*pools));
    wet = clamp(wet + (1.-wet)*rain*(.82+.18*pools),0.,1.);
    float dryRough = baseRough*detail;
    float wetRough = min(dryRough,.093+.17*detail);
    return vec3(max(.085,mix(dryRough,wetRough,wet)),1.-wet*.33,wet);
}

// Analytic indirect reflection of the horizon and broad solar aureole.
// Direct specular highlights and self-shadowing come from the lit material.
vec3 OA_glaze(vec3 N, vec3 V, vec3 base, float metal, vec3 coat,
                vec3 sun, vec4 weather, vec4 env) {
    vec3 R = reflect(-V,N);
    float height = smoothstep(-.25,.36,R.z);
    float dusk = OA_twilight(sun,weather.x);
    vec3 overhead = mix(vec3(.007,.024,.077),vec3(.137,.367,.693),env.x);
    overhead = mix(overhead,vec3(.127,.071,.101)*(.23+.77*env.x),dusk);
    vec3 horizon = OA_horizon(sun,weather,env);
    vec3 sky = mix(horizon,overhead,smoothstep(0.,1.,R.z))*(1.-.27*weather.x);
    vec3 ground = mix(vec3(.006,.009,.017),vec3(.076,.067,.053),env.x);
    vec3 light = mix(ground,sky,height);
    float g = clamp(dot(R,sun),0.,1.);
    light += OA_solarTint(sun)*pow(g,21.)*env.x*(1.-weather.x)*(.24+.67*dusk);
    float grazing = pow(1.-clamp(dot(V,N),0.,1.),4.5);
    vec3 f0 = mix(vec3(.033,.033,.033),base,metal);
    vec3 fresnel = f0 + (.89-f0)*grazing;
    float gloss = (.21+.64*coat.z+.19*metal)*(1.-.87*coat.x);
    return light*fresnel*gloss;
}
