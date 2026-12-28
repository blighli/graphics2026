#include "Packages/com.unity.render-pipelines.universal/ShaderLibrary/Core.hlsl"
float4 _OceanSun, _Optics;
float3 _OceanSunTint;
static const float R=6371.0, TOP=6471.0; // km
static const float3 BETA_R=float3(.0058,.0135,.0331);
static const float BETA_M=.004;
static const float3 EYE=float3(0,6371.003,0);

float distanceToSpace(float3 p,float3 d) {
    float b=dot(p,d);
    return sqrt(max(0.0,b*b+TOP*TOP-dot(p,p)))-b;
}
float2 densityAt(float3 p) {
    float h=max(0.0,length(p)-R);
    return exp(-h/float2(8,1.2));
}
float2 lightDepth(float3 p) {
    float3 L=_OceanSun.xyz;
    float stepLength=distanceToSpace(p,L)/8;
    float2 depth=0;
    [loop] for(int i=0;i<8;i++)
        depth+=densityAt(p+L*((i+.5)*stepLength))*stepLength;
    return depth;
}
float3 transmittance(float2 depth) {
    return exp(-BETA_R*depth.x-BETA_M*1.1*depth.y);
}
float3 directSunlight(float3 observer) {
    return _OceanSunTint*transmittance(lightDepth(observer));
}
// Keep extinction fixed when toggling source terms for comparison.
float3 skyLight(float3 d) {
    d=normalize(float3(d.x,max(.0001,d.y),d.z));
    float mu=dot(d,_OceanSun.xyz);
    float phaseR=3*(1+mu*mu)/(16*PI);
    const float g=.78;
    float phaseM=(1-g*g)/(4*PI*pow(max(.001,1+g*g-2*g*mu),1.5));
    float ds=distanceToSpace(EYE,d)/16;
    float2 depth=0;
    float3 radiance=0;
    [loop] for(int j=0;j<16;j++) {
        float3 p=EYE+d*((j+.5)*ds);
        float2 column=densityAt(p)*ds;
        float3 T=transmittance(depth+.5*column+lightDepth(p));
        radiance+=T*(_Optics.x*phaseR*BETA_R*column.x+_Optics.y*phaseM*BETA_M*column.y);
        depth+=column;
    }
    return radiance*(11*_OceanSunTint);
}
float3 displayColor(float3 c) {
    c=max(0,c);
    return saturate(c*(2.51*c+.03)/(c*(2.43*c+.59)+.14));
}
