// All shader functions use metres and east, north, up. Linear RGB radiance.
float OA_hash21(vec2 p) {
    vec3 q = fract(vec3(p.x,p.y,p.x) * vec3(.1031,.1030,.0973));
    q += dot(q,q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}
float OA_skyNoise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f *= f*(3.0-2.0*f);
    return mix(mix(OA_hash21(i),OA_hash21(i+vec2(1.,0.)),f.x),
                mix(OA_hash21(i+vec2(0.,1.)),OA_hash21(i+vec2(1.,1.)),f.x),f.y);
}
float OA_cloudField(vec2 p, float drift) {
    float a = .52;
    float value = 0.;
    for(int i=0; i<6; i++){
        value += a*OA_skyNoise(p);
        p = vec2(1.68*p.x-1.24*p.y,1.24*p.x+1.68*p.y) + vec2(3.91+drift,7.71);
        a *= .491;
    }
    return value;
}
// The warm band follows solar altitude; reduce it under an overcast sky.
// Keep the same horizon and spectrum for the water, sky and wet materials.
float OA_twilight(vec3 sun, float clouds) {
    return (1.-smoothstep(.035,.29,abs(sun.z)))*(1.-smoothstep(.1,.86,clouds));
}
vec3 OA_solarTint(vec3 sun) {
    return mix(vec3(1.,.397,.039),vec3(1.,.922,.764),smoothstep(.05,.45,sun.z));
}
vec3 OA_horizon(vec3 sun, vec4 weather, vec4 env) {
    float dusk = OA_twilight(sun,weather.x);
    vec3 haze = mix(vec3(.018,.036,.086),vec3(.516,.765,.934),env.x);
    vec3 rose = mix(vec3(.078,.063,.13),vec3(.385,.126,.163),env.x);
    haze = mix(haze,rose,dusk);
    vec3 grey = mix(vec3(.017,.027,.05),vec3(.242,.329,.409),env.x);
    return mix(haze,grey,smoothstep(.2,1.,weather.x)) + vec3(.34,.39,.43)*weather.z*(.17+.83*env.x) + env.z;
}
vec3 OA_skyRadiance(vec3 ray, vec3 sun, vec4 weather, vec4 env, float seconds) {
    float h = max(ray.z, 0.);
    float cloud = weather.x;
    float day = env.x;
    float dusk = OA_twilight(sun,cloud);
    vec3 haze = OA_horizon(sun,weather,env);
    vec3 zenith = mix(vec3(.001,.004,.022),vec3(.018,.156,.423),day);
    zenith = mix(zenith,vec3(.064,.097,.14)*(.14+.86*day),cloud);
    vec3 sky = mix(haze,zenith,1.-exp(-h*5.4));
    float mu = clamp(dot(sun,ray),-1.,1.);
    float toward = max(mu,0.);
    vec3 solar = OA_solarTint(sun);
    // Broad amber forward scattering with a cooler band in the earth's shadow.
    vec3 upper = mix(vec3(.018,.013,.044),vec3(.259,.081,.04),day);
    vec3 copper = mix(haze,upper,1.-exp(-h*3.5));
    float ember = (.16+.84*pow(toward,4.))*(1.-exp(-h*19.))*exp(-h*1.45);
    copper += vec3(.785,.194,.009)*ember*(.13+.87*day);
    sky = mix(sky,copper,dusk);
    float solarRadius = .012+.035*dusk;
    float angle = sqrt(max(0.,2.-2.*mu));
    float ring = max(0.,angle-solarRadius);
    float disc = 1.-smoothstep(solarRadius-.0017,solarRadius+.0017,angle);
    float visible = (1.-smoothstep(.36,.955,cloud))*smoothstep(-.085,.065,sun.z);
    float glow = .096*pow(toward,8.) + .304*exp(-ring*12.) + 2.1*exp(-ring*57.);
    sky += visible*solar*glow*(.61+.77*dusk);
    sky += visible*disc*vec3(16.,11.,.83+7.*(1.-dusk))*(.6+.4*smoothstep(.0,.08,h));
    float moon = max(0.,-mu);
    sky += (1.-day)*vec3(.39,.67,1.)*(.11*pow(moon,55.)+
            .23*pow(moon,890.)+2.3*smoothstep(.99966,.99977,moon));
    vec2 cells = ray.xy/(h+.61)*539.;
    float star = smoothstep(.994,1.,OA_hash21(floor(cells)))*
            (1.-smoothstep(.03,.34,length(fract(cells)-.5)));
    sky += vec3(.89,.92,1.)*star*smoothstep(.05,.36,h)*(1.-smoothstep(-.16,-.025,sun.z));

    // Two wind-sheared cloud decks. Spiral arms close around an offset typhoon eye.
    float speed = seconds*(.015+.032*weather.y+.033*weather.w);
    vec2 p = 1.30*ray.xy/(h+.23);
    vec2 eye = p - vec2(-.44,1.2);
    float radius = length(eye);
    float turn = weather.w*(1.16*log(1.+radius)-seconds*.083);
    vec2 storm = vec2(eye.x*cos(turn)-eye.y*sin(turn),eye.y*cos(turn)+eye.x*sin(turn));
    p = mix(p-speed*vec2(1.,-.42),storm,weather.w);
    float bands = sin(3.*atan(storm.y, storm.x)+4.5*log(1.+radius)+seconds*.24);
    float field = OA_cloudField(p*1.72, speed*.23) + weather.w*(.112*bands-.69*exp(-radius*radius*3.));
    float cut = .627-cloud*.396;
    float density = smoothstep(cut-.058,cut+.142,field)*smoothstep(.008,.139,h);
    density *= 1.-dusk*(.36+.57*pow(toward,8.));
    float silver = 1.-smoothstep(cut,cut+.21,field);
    float shade = OA_cloudField(p*1.72+sun.xy*.113,speed*.23);
    float light = clamp(.54+2.15*(field-shade)+.43*silver,0.,1.);
    vec3 grey = mix(vec3(.008,.019,.041),vec3(.282,.401,.54),day);
    vec3 lit = mix(vec3(.084,.112,.183),vec3(1.4,1.46,1.49),day);
    grey = mix(grey,vec3(.164,.089,.11)*(.18+.82*day),dusk);
    lit = mix(lit,vec3(1.12,.434,.172)*(.05+.95*day),dusk);
    vec3 cloudColor = mix(grey,lit,light);
    cloudColor *= (1.-.84*cloud*cloud);
    cloudColor += (.75+solar)*pow(max(0.,mu),12.)*silver*(1.-cloud)*day;
    cloudColor += vec3(.45,.54,.61)*weather.z*(.16+.84*day)+env.z*(.5+.8*silver);
    // Thin wind-combed cirrus diffuses the last light without erasing the disc.
    float veil = OA_skyNoise(p*vec2(9.,2.) + .9*field) * OA_skyNoise(p*vec2(23.,3.) + speed);
    sky += dusk*day*(1.-disc)*smoothstep(.025,.18,h)*vec3(.106,.057,.036)*(veil-.25);
    return max(vec3(.0,.0,.0), mix(sky,cloudColor, density));
}
