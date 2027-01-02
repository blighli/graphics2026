Shader "CloudWings/Metric grid"
{
    SubShader
    {
        Tags { "RenderType"="Opaque" "RenderPipeline"="UniversalPipeline" }
        Pass
        {
            Tags { "LightMode"="UniversalForwardOnly" }
            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #pragma multi_compile _ _MAIN_LIGHT_SHADOWS _MAIN_LIGHT_SHADOWS_CASCADE _MAIN_LIGHT_SHADOWS_SCREEN
            #pragma multi_compile_fragment _ _SHADOWS_SOFT
            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Lighting.hlsl"
            struct Varying { float4 clip:SV_POSITION; float3 world:TEXCOORD0; };
            Varying Vert(float4 pos:POSITION)
            {
                Varying o;
                o.world = TransformObjectToWorld(pos.xyz);
                o.clip = TransformWorldToHClip(o.world);
                return o;
            }
            float lines(float2 p, float pixels)
            {
                float2 aa = max(fwidth(p), 0.00001);
                float2 d = abs(frac(p-0.5)-0.5) / aa;
                float2 g = (1-smoothstep(0,pixels,d)) * (1-smoothstep(.1,.45,aa));
                return max(g.x,g.y);
            }
            half4 Frag(Varying i):SV_Target
            {
                float2 p = i.world.xz;
                float dist = distance(_WorldSpaceCameraPos, i.world);
                float grid = .18*lines(p/2.0,1.05)+.22*lines(p/10.0,1.45);
                float3 col = lerp(float3(.455,.602,.68),float3(.06,.15,.23),grid*1.62);
                float4 sc = TransformWorldToShadowCoord(i.world);
                float shadow = lerp(MainLightRealtimeShadow(sc),1.0,GetMainLightShadowFade(i.world));
                col *= lerp(float3(.61,.71,.82),float3(1,1,1),shadow);
                return half4(lerp(col,unity_FogColor.rgb,smoothstep(35,151,dist)),1);
            }
            ENDHLSL
        }
    }
}
