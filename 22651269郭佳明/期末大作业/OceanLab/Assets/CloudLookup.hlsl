TEXTURE2D(_OceanCloudAtlas);
SAMPLER(sampler_OceanCloudAtlas);
float _OceanCloudEnabled;
float _OceanOvercast;

float4 sampleCloud(float3 direction,float lod) {
    if(_OceanCloudEnabled<.5 || (direction.y<=0 && _OceanOvercast<.5)) return 0;
    float yaw=atan2(direction.x,direction.z);
    float elevation=asin(saturate(direction.y));
    float2 uv=float2(yaw/3.44+.5,elevation/1.26);
    if(_OceanOvercast>.5) uv=saturate(uv);
    else if(any(uv<0) || any(uv>1)) return 0;
    return SAMPLE_TEXTURE2D_LOD(_OceanCloudAtlas,sampler_OceanCloudAtlas,uv,lod);
}

float4 cloudAtDirection(float3 direction) {
    return sampleCloud(direction,0);
}

float4 cloudReflection(float3 direction) {
    // Average the cloud over a small angular cone for rough water.
    return lerp(.78,1,_OceanOvercast)*sampleCloud(direction,2.35);
}

float3 compositeClouds(float3 clearSky,float3 direction,float4 cloud) {
    if(_OceanOvercast>.5) return cloud.rgb;
    // Approximate the atmospheric path in front of the cloud layer.
    float haze=lerp(.36,.05,smoothstep(.035,.56,direction.y));
    return clearSky*(1-cloud.a)+lerp(cloud.rgb,cloud.a*clearSky,haze);
}

float cloudSunTransmission(float3 sunDirection) {
    if(_OceanOvercast>.5) return 0;
    return 1-cloudAtDirection(sunDirection).a;
}
