#ifndef WINDWARD_FIRST_LIGHT
#define WINDWARD_FIRST_LIGHT

// Linear lighting. Nautical bearings in the xz plane, height along y.
float4 _SeaSun;       // sun vector, daylight
float4 _SeaWeather;   // cloud cover, rain, snow, cyclone
float4 _SeaAir;       // seconds, haze, lightning, wave scale
float4 _SeaKey;       // effective sun / moon direction, intensity
float4 _SeaBeam;      // colour, twilight
float4 _SeaHull;      // east, north, yaw, speed through water
float4x4 _SeaToHull;
float4 _SeaCabin;     // interior, bilge depth, signal, sail opening

float seaHash(float2 p)
{
    float3 q = frac(p.xyx * float3(.1031, .1030, .0973));
    q += dot(q, q.yzx + 33.33);
    return frac((q.x + q.y) * q.z);
}
float seaNoise(float2 p)
{
    float2 i = floor(p), f = frac(p);
    f = f*f*(3-2*f);
    return lerp(lerp(seaHash(i), seaHash(i + float2(1,0)), f.x),
                lerp(seaHash(i + float2(0,1)), seaHash(i + 1), f.x), f.y);
}
float3 seaFilm(float3 x)
{
    // A gentle shoulder keeps the colour in sunlit canvas and copper.
    x = max(x, 0.);
    return saturate((x*(1.82*x + .14)) / (x*(1.8*x + .64) + .21));
}
float3 seaHorizon(float3 ray)
{
    float toward = pow(saturate(dot(ray, _SeaSun.xyz)), 4);
    float3 horizon = lerp(float3(.013,.036,.075), float3(.609,.809,1.02), _SeaSun.w);
    float3 dusk = lerp(float3(.55,.245,.19), float3(2.1,.85,.26), toward);
    return lerp(lerp(horizon, dusk, _SeaBeam.w),
        lerp(float3(.021,.031,.053), float3(.31,.387,.437), _SeaSun.w),
        smoothstep(.23,1.,_SeaWeather.x)) + _SeaAir.z;
}
float3 seaSky(float3 ray)
{
    float3 zenith = lerp(float3(.0018,.004,.018),float3(.048,.218,.481),_SeaSun.w);
    zenith = lerp(zenith, float3(.121,.092,.166), .82*_SeaBeam.w);
    zenith = lerp(zenith, zenith.bbb * .38, _SeaWeather.x * .87);
    return lerp(seaHorizon(ray), zenith + .62*_SeaAir.z, pow(saturate(ray.y*1.15),.51));
}
float3 seaMist(float3 rgb, float3 ray, float d)
{
    float m = 1 - exp(-max(0,d-9) * _SeaAir.y * (.68 + .45 * _SeaWeather.x));
    return lerp(rgb,seaHorizon(ray),m);
}
float2 localSea(float2 p, float4 hull)
{
    float2 r = float2(cos(hull.z),sin(hull.z));
    float2 d = p - hull.xy;
    return float2(dot(d,r), dot(d,float2(-r.y,r.x)));
}
#endif
