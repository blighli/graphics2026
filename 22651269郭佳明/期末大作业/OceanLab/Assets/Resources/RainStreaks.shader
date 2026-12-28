Shader "Ocean/RainStreaks" {
    SubShader {
        Tags { "RenderPipeline"="UniversalPipeline" "Queue"="Transparent" "RenderType"="Transparent" }
        Pass {
            Cull Off
            ZWrite Off
            ZTest LEqual
            Blend SrcAlpha OneMinusSrcAlpha

            HLSLPROGRAM
            #pragma target 4.5
            #pragma vertex vert
            #pragma fragment frag
            #include "../Optics.hlsl"
            #include "../CloudLookup.hlsl"
            #include "../RainWeather.hlsl"

            float4 _RainFall; // animation time, amount

            struct Attributes {
                float3 pos:POSITION;
                float2 corner:TEXCOORD0;
                float4 seed:TEXCOORD1;
            };
            struct Vary {
                float4 position:SV_POSITION;
                float2 texcoord:TEXCOORD0;
                float opacity:TEXCOORD1;
                float3 world:TEXCOORD2;
            };

            Vary vert(Attributes input) {
                float4 seed=input.seed;
                float depth=2.9+59*pow(seed.z,1.45);
                float fallHeight=lerp(12,27,seed.y);
                float fallSpeed=lerp(10,17,seed.w);
                float windSpeed=lerp(1.05,3.8,_RainFall.y)*lerp(.78,1.24,seed.z);
                float phase=frac(sin(dot(seed,float4(119.7,57.3,265.4,98.1)))*1297.3);
                float cycle=frac(phase+_RainFall.x*fallSpeed/fallHeight);
                float span=depth*1.69+2.6;
                float3 centre=float3((2*seed.x-1)*span+windSpeed*cycle*fallHeight/fallSpeed,
                                     (1-cycle)*fallHeight,depth);
                float3 along=normalize(float3(windSpeed,-fallSpeed,0));
                float3 across=normalize(cross(along,_WorldSpaceCameraPos-centre));

                float lengthM=lerp(.17,.43,seed.w)*(1+.22*_RainFall.y);
                float widthM=lerp(.007,.027,seed.w*seed.w);
                // Preserve subpixel coverage without making a distant drop opaque.
                float pixelWidth=max(.001,1.22*depth/_ScreenParams.y);
                float drawWidth=max(widthM,pixelWidth*1.20);
                float2 offset=input.corner-.5;
                float3 world=centre+across*(offset.x*drawWidth)+along*(offset.y*lengthM);
                float life=smoothstep(0,.075,cycle)*(1-smoothstep(.94,1,cycle));
                float randomVisibility=frac(sin(seed.x*198.7+seed.y*375.1)*417.1);
                float active=1-smoothstep(max(0,_RainFall.y-.11),_RainFall.y,randomVisibility);
                float distanceFade=smoothstep(2.9,6,depth)*(1-smoothstep(38,61,depth));

                Vary o;
                o.position=TransformWorldToHClip(world);
                o.texcoord=input.corner;
                o.world=world;
                o.opacity=life*active*distanceFade*min(1,widthM/drawWidth)*lerp(.17,.46,seed.w);
                return o;
            }

            float4 frag(Vary i):SV_Target {
                float crossWidth=abs(i.texcoord.x*2-1);
                float centerLine=1-smoothstep(.07,1,crossWidth);
                float taper=smoothstep(0,.51,i.texcoord.y)*(1-smoothstep(.70,1,i.texcoord.y));
                float alpha=i.opacity*centerLine*taper;
                clip(alpha-.001);
                alpha*=rainMistTransmission(_WorldSpaceCameraPos,i.world);
                float daylight=smoothstep(.012,.44,_OceanSun.y);
                float3 radiance=lerp(float3(.22,.29,.41),float3(.71,.80,.92),daylight);
                return float4(displayColor(radiance),alpha);
            }
            ENDHLSL
        }
    }
}
