Shader "Windward/Soundings"
{
    Properties
    {
        _Ripples ("Chop", 2D) = "gray" {}
        _Shelf ("Shoals", 2D) = "black" {}
        _Mirror ("Vessel reflection", 2D) = "black" {}
    }
    SubShader
    {
        Tags { "Queue"="Geometry+20" "RenderType"="Opaque" }
        Cull Off
        Pass
        {
            CGPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #include "UnityCG.cginc"
            #include "FirstLight.cginc"
            sampler2D _Ripples, _Shelf, _Mirror;
            float4 _WaveBase, _Region, _Raid, _Swimmer, _Founder;
            float4x4 _MirrorVP;
            float _Mirroring;
            struct v2f
            {
                float4 pos : SV_POSITION;
                float3 world : TEXCOORD0;
                float3 swell : TEXCOORD1;
                float4 mirror : TEXCOORD2;
            };
            float3 waves(float2 p)
            {
                float2 v = p-_WaveBase.xy;
                float2 q = float2(dot(v,_WaveBase.zw),dot(v,float2(-_WaveBase.w,_WaveBase.z)));
                float3 h = 0.;
                #define SWELL(X,Y,A,K,W,F) { float angle=(X*q.x+Y*q.y)*K-W*_SeaAir.x+F; \
                    float m=sin(angle); h.z+=A*(m+.22*m*m-.11); h.xy+=float2(X,Y)*(A*K*cos(angle)*(1.+.44*m)); }
                #include "Swells.cginc"
                #undef SWELL
                h.xy = h.x*_WaveBase.zw + h.y*float2(-_WaveBase.w,_WaveBase.z);
                return h * _SeaAir.w;
            }
            v2f vert(appdata_base v)
            {
                v2f o;
                o.world = mul(unity_ObjectToWorld,v.vertex).xyz;
                o.swell = waves(o.world.xz);
                o.world.y = o.swell.z;
                o.pos = UnityWorldToClipPos(o.world);
                o.mirror = mul(_MirrorVP,float4(o.world.x,0.,o.world.z,1.));
                return o;
            }
            float4 ripple(float2 p) { return tex2D(_Ripples,float2(p.x,1-p.y)); }
            float gap(float2 p)
            {
                float width = 3.12*(1.-.28*pow(saturate(-p.x*.1),2.4)-.99*pow(saturate(p.x/11.2),2.65));
                return max(max(-10.-p.x,p.x-11.14),abs(p.y)-width);
            }
            float wreck(float width, float depth, float n)
            {
                float ring = abs(width - 9.8*depth + 2.1*(n-.5));
                return (1-smoothstep(.12,1.87,ring))*smoothstep(.0,.13,depth)*(1-smoothstep(.31,.95,depth));
            }
            float4 frag(v2f i) : SV_Target
            {
                float2 p = i.world.xz;
                float t = _SeaAir.x;
                float3 view = _WorldSpaceCameraPos-i.world;
                float dist = length(view);
                float3 V = view / max(.001,dist);
                // Far below the pixel footprint of an individual ripple, lose
                // the detailed wave texture gradually into the salt haze.
                float range = dist * min(1.,36./max(36.,_WorldSpaceCameraPos.y));
                float3 horizon = seaHorizon(-V);
                float3 farWater = lerp(seaSky(float3(-V.x,.17,-V.z))*.67,horizon,
                    1.-exp(-range*(_SeaAir.y+.0005)));
                farWater += _SeaBeam.rgb*.29*_SeaBeam.w*pow(saturate(dot(-V.xz,_SeaSun.xz)),29.);
                if (range >= 340.) return float4(seaFilm(farWater),1.);
                float2 q = p-_Region.xy;
                float2 chart = float2(dot(q,_Region.zw),dot(q,float2(-_Region.w,_Region.z)));
                float2 shelf = tex2D(_Shelf,saturate(.5+chart*float2(1,-1)/512.)).rg;
                float4 a = ripple(p/14.-t*float2(.048,-.017));
                float4 b = ripple(float2(-p.y,p.x)/6.1+t*float2(.046,-.039));
                float4 c = ripple(p/2.55-t*float2(.061,.016));
                float4 f = ripple(p/42.-t*float2(.011,-.006));
                float2 detail = (a.rg-.5)*.43+(b.gr-.5)*float2(.285,-.285)+(c.rg-.5)*.205+(f.gr-.5)*float2(.32,-.32);
                float2 slopes = i.swell.xy + detail * (.93+.23*_SeaAir.w);
                float2 delta = p-_Swimmer.xy;
                float len = length(delta);
                float splash = _Swimmer.z*exp(-1.9*abs(len-.49))*sin(19.*len-8.*t);
                slopes += delta/max(len,.001) * .18 * splash;
                float3 N = normalize(float3(-slopes.x,1,-slopes.y));
                float3 R = reflect(-V,N);
                float nv = saturate(dot(N,V));
                float fresnel = .023+.977*pow(1.-nv,5.);
                float3 reflectSky = seaSky(float3(R.x,abs(R.y),R.z));
                float3 specular = reflectSky * (.74-.25*_SeaWeather.x);
                float day = _SeaSun.w;
                float gold = _SeaBeam.w;
                float light = saturate(dot(R,_SeaKey.xyz));
                float edge = 1.-light;
                float sparkle = 11.8*exp(-edge*2830.) + 1.92*exp(-edge*473.) + .171*exp(-edge*65.);
                float3 scatter = lerp(float3(.002,.059,.096),float3(.015,.358,.307),smoothstep(.02,.82,shelf.x));
                scatter = lerp(scatter,float3(.41,.61,.44),shelf.y*.68);
                float crest = i.swell.z/max(.1,_SeaAir.w);
                scatter *= (1.+.53*(f.b-.5)+.34*crest);
                scatter += float3(.003,.115,.103)*smoothstep(.28,.92,crest);
                scatter *= lerp(float3(.085,.135,.255),float3(.93,1.,1.),day)*(.96-.42*_SeaWeather.x);
                float2 hull = localSea(p,_SeaHull);
                float own = gap(hull), enemy = gap(localSea(p,_Raid));
                float edgeDistance = min(own+13.*smoothstep(.15,.88,_Founder.x),enemy+13.*smoothstep(.15,.88,_Founder.y));
                float contact = 1-smoothstep(-.39,2.15,edgeDistance);
                if (_SeaCabin.w > .05 && _Founder.x < .1)
                {
                    float3 local = mul(_SeaToHull,float4(i.world,1)).xyz;
                    if (gap(local.xz) < -.13 && local.y < 2.05) discard;
                }
                float2 ref = i.mirror.xy/max(.001,i.mirror.w)*.5+.5;
                ref += clamp(slopes*.102,-.065,.065);
                float4 mirror = tex2D(_Mirror,saturate(ref));
                float feather = smoothstep(.0,.065,min(min(ref.x,1-ref.x),min(ref.y,1-ref.y)));
                float opacity = _Mirroring*feather*mirror.a*smoothstep(.1,1.,i.mirror.w);
                specular = lerp(specular,mirror.rgb,.92*opacity);
                float3 water = lerp(scatter*(1-contact*.53),specular,saturate(fresnel+.115+.135*opacity));
                water += sparkle * _SeaBeam.rgb * (.35+gold*.66)*_SeaKey.w*(1-opacity);
                float aft = 9.-hull.x;
                float band = abs(abs(hull.y)-(.25+.287*aft+1.62*(b.b-.5)+.66*(a.b-.5)));
                float wake = (1.-smoothstep(.1,1.54+.025*max(0.,aft),band))*smoothstep(0.,8.,aft)*
                             (1.-smoothstep(15.,58.,aft))*smoothstep(.28,6.,_SeaHull.w);
                float coast = 6.*(shelf.x-.72)-i.swell.z*.7+(f.b-.5)*1.4;
                float beach = (1.-smoothstep(.02,1.22,abs(coast)))*(.49+.27*sin(coast*12.+t*2.1+f.b*5.));
                float strike = (1.-smoothstep(.02,.92,abs(edgeDistance)))*(.36+.19*sin(p.x*2.-t*3.));
                float intensity = max(max(wake,beach),max(strike,smoothstep(.52,.99,crest)*(.076+.25*_SeaAir.w)));
                intensity = max(intensity,max(wreck(own,_Founder.x,f.b),wreck(enemy,_Founder.y,f.b)));
                intensity = max(intensity,max(.0,splash)*.86);
                float foam = smoothstep(.605,.923,c.b*.4+b.b*.34+a.b*.26+intensity*.46)*smoothstep(.08,.51,intensity);
                float3 surf = lerp(float3(.62,.798,.834),float3(.66,.39,.26),gold)*(.10+.89*day)*(1.-_SeaWeather.x*.54);
                water = lerp(water,surf,foam);
                water += gold*float3(.089,.037,.009)*pow(saturate(dot(-V.xz,_SeaSun.xz)),16.);
                float3 nearWater = seaMist(water+_SeaAir.z*.65,-V,dist*1.15);
                return float4(seaFilm(lerp(nearWater,farWater,smoothstep(180.,340.,range))),1);
            }
            ENDCG
        }
    }
}
