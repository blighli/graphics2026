Shader "CloudWings/Morning"
{
    SubShader
    {
        Tags { "Queue"="Background" "RenderType"="Background" "PreviewType"="Skybox" }
        Cull Off ZWrite Off
        Pass
        {
            HLSLPROGRAM
            #pragma vertex Vert
            #pragma fragment Frag
            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"
            #include "../../ValleyNoise.hlsl"

            struct Varyings
            {
                float4 clip : SV_POSITION;
                float3 ray : TEXCOORD0;
            };

            Varyings Vert(float4 xyz : POSITION)
            {
                Varyings o;
                o.clip = TransformObjectToHClip(xyz.xyz);
                o.ray = xyz.xyz;
                return o;
            }

            half4 Frag(Varyings i) : SV_Target
            {
                float3 ray = normalize(i.ray);
                float up = saturate(ray.y);
                float3 sky = lerp(float3(1., .775, .562), float3(.15, .55, .975), smoothstep(0, .215, up));
                sky = lerp(sky, float3(.023, .202, .597), smoothstep(.09, .52, up));

                float2 uv = ray.xz / max(.021, up) * float2(2., 5.);
                float cloud = .53 * ValueNoise(uv) + .26 * ValueNoise(uv * 2.16)
                            + .13 * ValueNoise(uv * 4.6) + .08 * ValueNoise(uv * 8.5);
                sky = lerp(sky, float3(.998, .91, .81), smoothstep(.54, .76, cloud) * smoothstep(.015, .068, up) * .62);

                float glow = length(ray - normalize(float3(.355, .206, 1)));
                sky += float3(.92, .40, .117) * exp(-5.1 * glow) + float3(.53, .51, .21) * exp(-28 * glow);
                return half4(lerp(sky, float3(1.5, 1.38, 1.07), 1. - smoothstep(.026, .0274, glow)), 1.);
            }
            ENDHLSL
        }
    }
}
