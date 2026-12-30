Shader "Windward/Spindrift"
{
    SubShader
    {
        Tags { "Queue"="Transparent+10" "RenderType"="Transparent" }
        Blend SrcAlpha OneMinusSrcAlpha
        ZWrite Off Cull Off
        Pass
        {
            CGPROGRAM
            #pragma vertex vert
            #pragma fragment frag
            #include "UnityCG.cginc"
            struct v2f { float4 pos:SV_POSITION; float3 uv:TEXCOORD0; float4 tint:COLOR; };
            v2f vert(appdata_full v)
            {
                v2f o;
                o.pos = UnityObjectToClipPos(v.vertex);
                o.tint = v.color;
                o.uv = v.texcoord.xyz;
                return o;
            }
            float4 frag(v2f i):SV_Target
            {
                float r = dot(i.uv.xy,i.uv.xy);
                float soft = 1-smoothstep(.02,1.,r);
                float hard = 1-smoothstep(.82,1.,r);
                float alpha = i.uv.z < 0 ? 1 : lerp(soft,hard,saturate(i.uv.z));
                return float4(i.tint.rgb,i.tint.a*alpha);
            }
            ENDCG
        }
    }
}
