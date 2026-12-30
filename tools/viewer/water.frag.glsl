vec2 OA_relative(vec2 p, vec4 vessel) {
    vec2 axis=vec2(cos(vessel.z),sin(vessel.z));
    vec2 v=p-vessel.xy;
    return vec2(dot(v,axis),dot(v,vec2(-axis.y,axis.x)));
}
float OA_contact(vec2 p) {
    float stern=max(0.,-p.x-8.6);
    float bow=max(0.,p.x-1.);
    float halfBeam=3.25*(1.-.22*pow(min(1.,abs(p.x)*.103),2.7));
    return length(vec2(max(stern*1.85,bow*.258),p.y))-halfBeam;
}
// A collapsing waterline pushes a broken ring of foam out over the waves.
float OA_founder(float gap, float sink, float noise) {
    float life = smoothstep(.0,.13,sink)*(1.-smoothstep(.31,.95,sink));
    float front = gap - 9.8*sink + 2.1*(noise-.5);
    float ring = 1.-smoothstep(.12,1.87,abs(front));
    return life*(.8*ring + .37*(1.-smoothstep(-1.3,1.,front)));
}
// Inputs in world metres. V points to the camera. The two maps store linear data.
vec3 OA_seaRadiance(vec3 P, vec3 V, vec3 sun, vec4 weather, vec4 env,
                   float seconds, float spin, sampler2D ripples,
                   sampler2D shelf,
                   sampler2D mirrorTex,
                   vec3 camRight, vec3 camUp, vec3 camForward, vec4 hull, vec4 enemy, vec3 eyeMetres, float openGL) {
    vec2 p = P.xy;
    float d = length(P-eyeMetres);
    float km = .001*d;
    // Invert the same island transform as Voyage::distance, including scale.
    vec2 local = p - region.xy;
    vec2 chart = vec2(dot(local,region.zw), dot(local,vec2(-region.w,region.z)));
    vec2 depth = texture(shelf,clamp(.5+chart/512.,.001,.999)).rg;
    float shallow = smoothstep(.02,.82,depth.x);
    vec4 a = texture(ripples, p/14.-seconds*vec2(.048,-.017));
    vec4 b = texture(ripples,vec2(-p.y,p.x)/6.1+seconds*vec2(.046,-.039));
    vec4 c = texture(ripples, p/2.55-seconds*vec2(.061,.016));
    vec4 f = texture(ripples, p/42.-seconds*vec2(.011,-.006));
    vec3 wave = OA_swell(p-waveBase,seconds,spin,env.w);
    // Cross-running trains of short and capillary waves. Preserve anisotropy
    // as the camera approaches the horizon. The long waves still match the hull.
    vec2 fine = (a.rg-.5)*.43 + (b.gr-.5)*vec2(.285,-.285) + (c.rg-.5)*.205 + (f.gr-.5)*vec2(.32,-.32);
    float distanceFade = 1.-smoothstep(15.,84.,d);
    vec2 grad = wave.xy + fine*(.98+.42*env.w+.116*distanceFade);
    vec2 offset = p-swimmer.xy;
    float radius = length(offset);
    float stroke = swimmer.z*exp(-1.9*abs(radius-.49))*sin(radius*19.-seconds*8.);
    grad += offset/max(.001,radius)*.18*stroke;
    vec3 N = normalize(vec3(-grad,1.));
    vec3 R = reflect(-V,N);
    float nv = clamp(dot(N,V),0.,1.);
    float fresnel = .0204+.9796*pow(1.-nv,5.);
    float dusk = OA_twilight(sun,weather.x);
    vec3 haze = OA_horizon(sun,weather,env);
    vec3 zenith = mix(vec3(.003,.012,.049),vec3(.036,.23,.466),env.x);
    zenith = mix(zenith, vec3(.067,.106,.214)*(.3+.7*env.x),dusk);
    vec3 reflectedSky = mix(haze,zenith,1.-exp(-abs(R.z)*5.8));
    vec3 reflection = reflectedSky*(.61-.22*weather.x);
    // A thin translucent crest and longer green-blue absorption in the trough.
    float height = wave.z / max(.1,env.w);
    float back = clamp(dot(-V.xy,sun.xy),0.,1.);
    float crest = smoothstep(.19,.93,height)*(.28+.72*back);
    vec3 body = mix(vec3(.002,.062,.092),vec3(.013,.354,.303),shallow);
    body = mix(body,vec3(.38,.619,.461),depth.y*.72);
    body *= 1.+.53*(f.b-.5)+.38*height;
    body += vec3(.003,.127,.119)*crest;
    body *= mix(vec3(.035,.092,.224),vec3(.81,1.,1.),env.x)*(.94-.53*weather.x);
    body = mix(body,body*vec3(.34,.33,.61)+vec3(.007,.003,.009),dusk);
    // Hull contact and wave shadow. The shoal term follows the *actual* island contours.
    vec2 deck = OA_relative(p,hull);
    vec2 edges = vec2(OA_contact(deck),OA_contact(OA_relative(p,enemy)));
    vec2 wetEdges = edges + 7.*smoothstep(vec2(.10),vec2(.42),submerge);
    float gap = min(wetEdges.x,wetEdges.y);
    float ship = 1.-smoothstep(-.2,1.85,gap);
    body *= (1.-ship*.73)*(1.-.37*depth.y);
    vec3 lightDir = env.x>.41 ? sun : -sun;
    float g = clamp(dot(R,lightDir),0.,1.);
    // Linear HDR values keep the broad scatter and the individual hot facets
    // distinct. A wider lobe at grazing angles breaks up the low sun's trail.
    float spread = 1.-smoothstep(.02,.46,abs(lightDir.z));
    float edge = 1.-g;
    float hot = 14.8*exp(-edge*3130.)+1.77*exp(-edge*561.);
    float halo = .164*exp(-edge*74.)+.031*exp(-edge*14.);
    float glint = (hot*(.62+.78*spread)+halo*(.87+.93*spread))*(.2+.8*env.x);
    vec3 glintColor = mix(vec3(.17,.34,.85),OA_solarTint(sun),smoothstep(-.12,.055,sun.z));
    glintColor *= mix(vec3(1.,1.,1.),vec3(1.34,1.22,.66),dusk*smoothstep(-.12,.056,sun.z));
    // Atmospheric scattering, sampled along R, remains softer than the disc.
    reflection += glintColor*pow(g,23.)*(.042+.065*dusk)*(1.-weather.x);
    // Project a reflected ray onto the mirror camera. Its vertical axis is reversed.
    // WebGL has a bottom-left origin. UE's HDR capture stores inverse opacity.
    float invZ = 1./max(.01,-dot(V,camForward));
    vec2 uv = .5+vec2(-dot(V,camRight),dot(V,camUp))*invZ;
    vec2 split = vec2(dot(grad,camRight.xy),dot(grad,camForward.xy));
    uv += split*clamp(.22-d*.00092,.014,.22);
    uv.y = mix(1.-uv.y,uv.y,openGL);
    vec4 mirrorColor = texture(mirrorTex,uv);
    vec2 inside = smoothstep(vec2(0.,0.),vec2(.028,.028),min(uv,1.-uv));
    float opaque = mix(1.-mirrorColor.a,mirrorColor.a,openGL);
    float cover = inside.x*inside.y*clamp(opaque,0.,1.)*(1.-shallow*.44);
    reflection = mix(reflection,mirrorColor.rgb,cover);
    body *= 1.-cover*.20;
    vec3 water = mix(body,reflection,min(.98,.044+fresnel*.96));
    water += glintColor*glint*(1.-.97*weather.x)*(1.-.85*ship)*(1.-.91*cover);
    float ripple = .27*a.b+.29*b.b+.28*c.b+.16*f.b;
    float coast = 6.*(depth.x-.72)-wave.z*.7+(f.b-.5)*1.4;
    float lace = .5+.5*sin(coast*12.+seconds*2.1+f.b*5.);
    float beach = (1.-smoothstep(.02,1.22,abs(coast)))*(.37+.53*lace);
    float strike = (1.-smoothstep(.02,.92,abs(gap)))*(.36+.19*sin(p.x*2.-seconds*3.));
    float aft = 9.-deck.x;
    float pace = smoothstep(.28,6.,hull.w);
    float band = abs(abs(deck.y)-(.25+.287*aft+1.62*(b.b-.5)+.66*(a.b-.5)));
    float wake = (1.-smoothstep(.1,1.54+.025*max(0.,aft),band))*smoothstep(0.,8.,aft)*
                 (1.-smoothstep(15.,58.,aft))*pace;
    wake += .49*pace*(1.-smoothstep(1.8,5.2,abs(deck.y)))*smoothstep(17.,22.,aft)*(1.-smoothstep(22.,44.,aft));
    float breaker = smoothstep(.44,.98,height)*(.076+.33*env.w);
    float intensity = max(max(breaker,wake),max(strike,beach));
    intensity = max(intensity, .83*stroke);
    if (submerge.x>0.) intensity=max(intensity,OA_founder(edges.x,submerge.x,f.b));
    if (submerge.y>0.) intensity=max(intensity,OA_founder(edges.y,submerge.y,f.b));
    float foam = smoothstep(.566,.937,ripple+intensity*.45)*smoothstep(.08,.51,intensity);
    foam *= .55+.45*smoothstep(.25,.85,c.b);
    vec3 surf = mix(vec3(.61,.764,.812),vec3(.296,.177,.16),dusk);
    water = mix(water,surf*(.067+.98*env.x)*(1.-weather.x*.52),foam);
    // Sea spray catches the low sun even between specular peaks.
    water += vec3(.122,.047,.016)*env.x*dusk*pow(back,21.)*smoothstep(14.,128.,d);
    haze += dusk*vec3(.205,.054,.007)*pow(back,14.)*env.x;
    float fog = 1.-exp(-km*(.52+env.y*830.));
    return mix(water+env.z*.52,haze,fog);
}
