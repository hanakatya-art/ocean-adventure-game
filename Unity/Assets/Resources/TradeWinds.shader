Shader "Windward/Trade winds"
{
    SubShader
    {
        Tags { "Queue"="Background" "RenderType"="Background" "PreviewType"="Skybox" }
        Cull Off ZWrite Off
        Pass
        {
            CGPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #include "UnityCG.cginc"
            #include "FirstLight.cginc"
            struct v2f { float4 pos : SV_POSITION; float3 ray : TEXCOORD0; };
            v2f vert(appdata_base v)
            {
                v2f o;
                o.pos = UnityObjectToClipPos(v.vertex);
                o.ray = mul(unity_ObjectToWorld,v.vertex).xyz - _WorldSpaceCameraPos;
                return o;
            }
            float layers(float2 p)
            {
                float2x2 r = float2x2(1.66,1.35,-1.35,1.66);
                float n = .52*seaNoise(p);
                p = mul(r,p);
                n += .265*seaNoise(p);
                p = mul(r,p);
                n += .137*seaNoise(p);
                return n+.078*seaNoise(mul(r,p));
            }
            float4 frag(v2f i) : SV_Target
            {
                float3 ray = normalize(i.ray);
                float3 rgb = seaSky(ray);
                float g = saturate(dot(ray,_SeaSun.xyz));
                float moon = saturate(dot(ray,-_SeaSun.xyz));
                float gold = _SeaBeam.w;
                float day = _SeaSun.w;
                float3 beam = lerp(float3(1,.935,.754),float3(1,.483,.151),gold);
                rgb += beam * (.19*pow(g,11)+.25*pow(g,55)+.51*pow(g,325)+2.*pow(g,1340)) * day;
                float disc = smoothstep(.999735,.999814,g);
                rgb += disc * float3(5.8,4.74,2.21) * day;
                rgb += (.25*pow(moon,58)+.46*pow(moon,885)+2.1*smoothstep(.99979,.99984,moon))
                    * float3(.47,.69,1) * (1-day);
                float2 uv = ray.xz / max(.08,ray.y+.043);
                float2 starCell = uv*126.;
                float star = smoothstep(.996,1.,seaHash(floor(starCell))) *
                    (1-smoothstep(.045,.32,length(frac(starCell)-.5)));
                rgb += star*(1.-day)*smoothstep(.04,.46,ray.y);
                float2 sky = uv * float2(1.45,2.14) + float2(-.009,.004)*_SeaAir.x;
                float storm = _SeaWeather.x;
                float n = layers(sky);
                float clouds = smoothstep(.55-.45*storm,.681-.33*storm,n);
                clouds *= smoothstep(.005,.14,ray.y);
                float3 sunlit = lerp(float3(.945,1.,1.02),float3(1.,.584,.327),gold);
                float edge = saturate((layers(sky+_SeaSun.xz*.24)-n)*3.+.53);
                float3 body = lerp(float3(.37,.435,.53),sunlit,.93*edge);
                body *= lerp(float3(.063,.082,.128),float3(1.,1.,1.),day);
                body *= 1.-.76*storm;
                body += _SeaAir.z + day*beam*pow(g,36)*edge*.68;
                rgb = lerp(rgb,body,clouds*(.785+.21*storm));
                return float4(seaFilm(rgb),1);
            }
            ENDCG
        }
    }
}
