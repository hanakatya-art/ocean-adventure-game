Shader "Windward/Timber"
{
    Properties
    {
        _MainTex ("Colour", 2D) = "white" {}
        _Detail ("Detail normal", 2D) = "gray" {}
        _Mask ("Occlusion, roughness, metal", 2D) = "white" {}
        _Surface ("Roughness, metal, rain, tide", Vector) = (.7,0,0,0)
        _Varnish ("Varnish", Float) = 0
        _Glass ("Lantern", Float) = 0
        _Cutout ("Cutout", Float) = 0
        _Canvas ("Translucency", Float) = 0
        _Textured ("Has surface maps", Float) = 0
        _Cull ("Culling", Float) = 2
        _Glow ("Emission", Color) = (0,0,0,0)
    }
    SubShader
    {
        Tags { "Queue"="Geometry" "RenderType"="Opaque" }
        Cull [_Cull]
        Pass
        {
            Tags { "LightMode"="ForwardBase" }
            CGPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #pragma multi_compile_fwdbase nolightmap nodynlightmap nodirlightmap novertexlight
            #include "UnityCG.cginc"
            #include "AutoLight.cginc"
            #include "FirstLight.cginc"
            sampler2D _MainTex, _Detail, _Mask;
            float4 _Surface, _Glow;
            float _Varnish, _Textured, _Glass, _Cutout, _Canvas;
            struct v2f
            {
                float4 pos : SV_POSITION;
                float3 world : TEXCOORD0;
                float3 normal : TEXCOORD1;
                float4 tangent : TEXCOORD2;
                float2 uv : TEXCOORD3;
                float3 tint : COLOR;
                SHADOW_COORDS(4)
            };
            v2f vert(appdata_full v)
            {
                v2f o;
                o.pos = UnityObjectToClipPos(v.vertex);
                o.world = mul(unity_ObjectToWorld,v.vertex).xyz;
                o.normal = UnityObjectToWorldNormal(v.normal);
                o.tangent = float4(mul((float3x3)unity_ObjectToWorld,v.tangent.xyz),v.tangent.w*unity_WorldTransformParams.w);
                o.uv = v.texcoord.xy;
                o.tint = v.color.rgb;
                TRANSFER_SHADOW(o);
                return o;
            }
            float4 frag(v2f i, fixed side : VFACE) : SV_Target
            {
                float4 c = tex2D(_MainTex,i.uv);
                clip(c.a-_Cutout);
                float3 tint = c.rgb*i.tint;
                float3 mask = lerp(float3(1,1,1),tex2D(_Mask,i.uv).rgb,_Textured);
                float3 V = _WorldSpaceCameraPos-i.world;
                float distanceToEye = length(V);
                V /= max(.001,distanceToEye);
                float3 N = normalize(i.normal);
                float3 T = i.tangent.xyz - dot(i.tangent.xyz,N)*N;
                T *= rsqrt(max(dot(T,T),.0001));
                float3 B = cross(N,T)*i.tangent.w;
                float3 normalMap = tex2D(_Detail,i.uv).xyz * 2 - 1;
                N = normalize(N + (T*normalMap.x+B*normalMap.y)*_Textured*.86) * (side < 0 ? -1 : 1);
                float3 L = _SeaKey.xyz;
                float3 H = normalize(L+V);
                float nv = saturate(dot(N,V));
                float nl = dot(N,L);
                float shadow = SHADOW_ATTENUATION(i);
                float3 cabin = mul(_SeaToHull,float4(i.world,1)).xyz;
                float underDeck = _SeaCabin.x * (1-smoothstep(1.8,2.28,cabin.y))
                                 * (1-smoothstep(9.,10.,abs(cabin.x))) * (1-smoothstep(3.,3.56,abs(cabin.z)));
                float spray = (1-smoothstep(.32,1.8,i.world.y))*_Surface.w;
                float rain = _Surface.z*_SeaWeather.y*saturate(.51+N.y*.58);
                float wet = saturate(max(spray, rain)*(1-underDeck) + _Varnish*.21);
                tint *= 1 - wet*.25;
                float snow = smoothstep(.32,.83,N.y)*_SeaWeather.z*(1-underDeck)*.59;
                tint = lerp(tint,float3(.79,.88,.97),snow);
                float metal = _Surface.y*mask.b;
                float rough = clamp(_Surface.x*mask.g*(1.-.56*wet),.14,.97);
                float3 sun = _SeaBeam.rgb * _SeaKey.w * shadow;
                float3 diffuse = sun*(max(nl,0)+_Canvas*saturate(-nl)*.54);
                float3 hemi = lerp(float3(.226,.174,.156),float3(.447,.611,.793),.5+.48*N.y);
                hemi *= lerp(.20,.93,_SeaSun.w)*(1-.35*_SeaWeather.x);
                hemi += lerp(float3(.05,.072,.11),float3(.112,.097,.075),_SeaSun.w)*nv;
                float3 albedo = (hemi + diffuse) * tint * mask.r * (1-.73*metal);
                float3 F0 = lerp(float3(.035,.036,.038),tint,metal);
                float3 F = F0 + (1-F0)*pow(1-saturate(dot(V,H)),5);
                float a = rough*rough;
                float d = saturate(dot(H,N));
                float den = d*d*(a*a-1)+1;
                float D = a*a/(3.14159*den*den+.00001);
                float vis = .25 / max(.14,lerp(nv,1.,rough*.65));
                float3 gloss = sun*F*D*vis*saturate(nl);
                float3 reflected = reflect(-V,N);
                float3 sky = seaSky(reflected) * smoothstep(-.18,.36,reflected.y);
                float3 coat = F0 + (1-F0)*pow(1-nv,5);
                gloss += sky*coat*(.14+.78*wet+.45*_Varnish+.55*metal)*(1-.65*rough);
                float3 rgb = albedo + gloss + _SeaAir.z*tint;
                float2 lightDelta = float2(cabin.x+1.3,cabin.y-1.5);
                float glow = .56 + .54/(1+dot(lightDelta,lightDelta)*.11);
                rgb = lerp(rgb,tint*float3(1.11,.788,.574)*glow*(.63+.39*nv)+gloss*.19,underDeck);
                rgb += _Glass * float3(1.3,.66,.195)*(1.45-_SeaSun.w*.9);
                rgb += _Glow.rgb;
                return float4(seaFilm(seaMist(rgb,-V,distanceToEye)),1);
            }
            ENDCG
        }
        Pass
        {
            Name "ShadowCaster"
            Tags { "LightMode"="ShadowCaster" }
            ZWrite On
            CGPROGRAM
            #pragma vertex shadowVertex
            #pragma fragment shadowPixel
            #pragma multi_compile_shadowcaster
            #include "UnityCG.cginc"
            sampler2D _MainTex;
            float _Cutout;
            struct shadowVaryings { V2F_SHADOW_CASTER; float2 uv : TEXCOORD1; };
            shadowVaryings shadowVertex(appdata_base v)
            {
                shadowVaryings o;
                o.uv = v.texcoord.xy;
                TRANSFER_SHADOW_CASTER_NORMALOFFSET(o)
                return o;
            }
            float4 shadowPixel(shadowVaryings i) : SV_Target
            {
                clip(tex2D(_MainTex,i.uv).a-_Cutout);
                SHADOW_CASTER_FRAGMENT(i)
            }
            ENDCG
        }
    }
    FallBack Off
}
