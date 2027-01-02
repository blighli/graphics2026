Shader "CloudWings/SoftSea"
{
    SubShader
    {
        Tags { "RenderType"="Opaque" "RenderPipeline"="UniversalPipeline" "Queue"="Geometry-2" }
        Cull Off ZWrite On
        Pass
        {
            HLSLPROGRAM
            #pragma target 4.5
            #pragma vertex Vert
            #pragma fragment Frag
            #include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"

            struct Varyings
            {
                float4 clip : SV_POSITION;
                float3 world : TEXCOORD0;
            };

            Varyings Vert(float3 pos : POSITION)
            {
                Varyings o;
                o.world = TransformObjectToWorld(pos);
                o.clip = TransformWorldToHClip(o.world);
                return o;
            }

            #include "../../ValleyNoise.hlsl"

            // 四层值噪声叠加，先确定大范围起伏，再补足小尺度轮廓。
            float CloudHeight(float2 p)
            {
                p = mul(float2x2(.86, -.51, .51, .86), p) * .134;
                float h = ValueNoise(p) * .52 + ValueNoise(p * 2.13 - 3.43) * .267
                        + ValueNoise(p * 4.41 + 1.46) * .141 + ValueNoise(p * 9.16 + 5.07) * .072;
                return (h - .53) * 15.;
            }

            half4 Frag(Varyings i) : SV_Target
            {
                float3 ray = normalize(i.world - _WorldSpaceCameraPos);
                float scale = -1. / min(ray.y, -.025);
                // 各条视线按相同的高度差步进。首个采样点加入亚像素扰动，减轻条带。
                float start = max(0., (_WorldSpaceCameraPos.y - 5.7 + .275 * Hash2D(floor(i.clip.xy))) * scale);
                float3 p = _WorldSpaceCameraPos + ray * start;
                float3 sum = 0;
                float transmittance = 1.;
                float2 lightDir = normalize(float2(.46, 1.));
                [loop] for (int k = 0; k < 37; k++)
                {
                    float top = CloudHeight(p.xz);
                    float density = saturate((top - p.y + 1.6) * .245);
                    if (density > .001)
                    {
                        float nextHeight = CloudHeight(p.xz + lightDir * .94);
                        float light = saturate(.45 + .335 * (top - nextHeight) + .061 * p.y);
                        float3 cloud = lerp(float3(.134, .408, .826), float3(1.06, .98, .825), light);
                        cloud = lerp(cloud, float3(1.015, .877, .62), .13 * smoothstep(-3.6, 5., p.y));
                        float alpha = 1. - exp(-1.22 * density);
                        sum += cloud * transmittance * alpha;
                        transmittance *= 1. - alpha;
                    }
                    if (transmittance < .01) break;
                    p += ray * (.36 * scale);
                }
                sum += transmittance * float3(.657, .837, .988);
                float distanceToHorizon = _WorldSpaceCameraPos.y * scale;
                float glow = exp(-4.22 * length(ray - normalize(float3(.436, .196, 1))));
                sum = lerp(sum, float3(.627, .78, .909), 1. - exp(-.009 * distanceToHorizon));
                return half4(sum + glow * float3(1.3, .58, .159), 1.);
            }
            ENDHLSL
        }
    }
}
