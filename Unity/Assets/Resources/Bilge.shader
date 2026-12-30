Shader "Windward/Bilge"
{
    Properties { _Ripples ("Ripples", 2D) = "gray" {} }
    SubShader
    {
        Tags { "Queue"="Transparent" "RenderType"="Transparent" }
        Blend SrcAlpha OneMinusSrcAlpha
        Cull Off ZWrite Off
        Pass
        {
            CGPROGRAM
            #pragma target 3.5
            #pragma vertex vert
            #pragma fragment frag
            #include "UnityCG.cginc"
            #include "FirstLight.cginc"
            sampler2D _Ripples;
            float4 _Boots;
            float4 _Leaks[10];
            struct v2f { float4 pos : SV_POSITION; float3 world : TEXCOORD0; float2 hull:TEXCOORD1; };
            v2f vert(appdata_base v)
            {
                v2f o;
                o.pos = UnityObjectToClipPos(v.vertex);
                o.world = mul(unity_ObjectToWorld,v.vertex).xyz;
                o.hull = mul(_SeaToHull,float4(o.world,1)).xz;
                return o;
            }
            float4 frag(v2f i):SV_Target
            {
                float t = _SeaAir.x;
                float2 uv = i.hull;
                float2 slope = (tex2D(_Ripples,uv*.123+float2(.03,-.02)*t).rg+
                                tex2D(_Ripples,uv.yx*.271-float2(.06,.02)*t).gr-1.)*.39;
                float foam = 0;
                [unroll] for (int j=0; j<10; j++)
                {
                    float2 delta = uv-_Leaks[j].xy;
                    float r = length(delta);
                    float q = exp(-4.5*r)*_Leaks[j].z;
                    slope += delta/max(.005,r)*q*.54*cos(29.*r-t*16.);
                    foam += q*(.73+.28*sin(43.*r-12.*t));
                }
                float2 foot = uv-_Boots.xy;
                float dist = length(foot);
                float wake = exp(-3.*abs(dist-.29))*_Boots.z;
                slope += foot/max(.05,dist)*wake*.24*cos(dist*21.-t*10.);
                foam += wake*.24*max(0,sin(dist*21.-t*10.));
                float3 V = normalize(_WorldSpaceCameraPos-i.world);
                float3 N = normalize(float3(-slope.x,1,-slope.y));
                float grazing = pow(1.-saturate(abs(dot(V,N))),3.);
                float depth = smoothstep(.02,.88,_SeaCabin.y);
                float3 rgb = lerp(float3(.023,.118,.14),float3(.005,.043,.062),depth);
                rgb += float3(.055,.124,.172)*grazing + float3(.27,.15,.061)*pow(saturate(dot(N,V)),16.);
                rgb += float3(.24,.411,.445)*pow(saturate(dot(reflect(-V,N),normalize(float3(.21,.68,.83)))),49.);
                return float4(lerp(rgb,float3(.77,.96,.98),saturate(foam)),saturate(.39+.36*depth+.31*grazing+foam));
            }
            ENDCG
        }
    }
}
