Shader "CloudWings/Highland"
{
    SubShader
    {
        Tags { "RenderType"="Opaque" "RenderPipeline"="UniversalPipeline" }
        Cull Off
        Pass
        {
            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"

            struct Varyings
            {
                float4 clip : SV_POSITION;
                float3 world : TEXCOORD0;
                float4 tint : COLOR;
            };

            Varyings Vert(float3 pos : POSITION, float4 col : COLOR)
            {
                Varyings o;
                o.world = TransformObjectToWorld(pos);
                o.clip = TransformWorldToHClip(o.world);
                o.tint = col;
                return o;
            }

            half4 Frag(Varyings i) : SV_Target
            {
                float3 delta = i.world - _WorldSpaceCameraPos;
                float range = length(delta);
                float sunDistance = length(normalize(delta) - normalize(float3(.436, .196, 1.)));
                float3 mist = lerp(float3(.34, .629, .91), float3(.989, .646, .427), exp(-sunDistance * 3.31));

                // 远山随距离褪色，谷底通过高度雾接入云层。
                float fog = 1. - exp(-.00575 * max(0., range - 16.));
                fog = 1. - (1. - fog) * (1. - .995 * (1. - smoothstep(-4.5, 7., i.world.y)));
                float3 color = lerp(i.tint.rgb, mist, fog);
                color += float3(1., .6, .24) * exp(-6.6 * sunDistance) * smoothstep(19., 120., range) * .65;
                return half4(color, 1.);
            }
            ENDHLSL
        }
    }
}
