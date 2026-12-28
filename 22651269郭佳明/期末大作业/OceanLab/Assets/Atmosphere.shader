Shader "Ocean/Atmosphere" {
 SubShader {
  Tags { "RenderPipeline"="UniversalPipeline" "Queue"="Geometry-100" }
  Pass {
   Cull Off ZWrite Off
   HLSLPROGRAM
   #pragma vertex vert
   #pragma fragment frag
   #pragma target 4.5
   #include "Optics.hlsl"
   #include "CloudLookup.hlsl"
   float _SunDiskChordRadius;
   struct Vary { float4 pos:SV_POSITION; float3 dir:TEXCOORD0; };
   Vary vert(float3 p:POSITION) {
       Vary o;
       o.pos=TransformWorldToHClip(p);
       o.dir=p-_WorldSpaceCameraPos;
       return o;
   }
   float4 frag(Vary i):SV_Target {
       float3 d=normalize(i.dir);
       float sunDistance=length(d-_OceanSun.xyz);
       float edge=max(.00015,.64*fwidth(sunDistance));
       float disk=1-smoothstep(_SunDiskChordRadius-edge,_SunDiskChordRadius+edge,sunDistance);
       float4 cloud=cloudAtDirection(d);
       float3 clearSky=_OceanOvercast>.5?0:skyLight(d);
       float3 color=compositeClouds(clearSky,d,cloud);
       // Keep the disk bright while leaving headroom for the selected tint.
       color+=disk*8.5*directSunlight(EYE)*(1-cloud.a)*(1-_OceanOvercast);
       return float4(displayColor(color),1);
   }
   ENDHLSL
  }
 }
}
