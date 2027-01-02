Shader "CloudWings/Daylight"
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
            struct Varying { float4 clip:SV_POSITION; float3 ray:TEXCOORD0; };
            Varying Vert(float4 p:POSITION)
            {
                Varying o;
                o.clip=TransformObjectToHClip(p.xyz);
                o.ray=p.xyz;
                return o;
            }
            half4 Frag(Varying i):SV_Target
            {
                float3 dir=normalize(i.ray);
                float a=saturate(dir.y*1.9);
                float3 sky=lerp(unity_FogColor.rgb,float3(.105,.45,.79),pow(a,.67));
                float sun=saturate(dot(dir,normalize(float3(-.47,.34,.93))));
                return half4(sky + float3(.27,.19,.09)*pow(sun,12),1);
            }
            ENDHLSL
        }
    }
}
