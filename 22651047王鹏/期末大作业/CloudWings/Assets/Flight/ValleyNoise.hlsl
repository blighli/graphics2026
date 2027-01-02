#ifndef CLOUD_WINGS_NOISE_INCLUDED
#define CLOUD_WINGS_NOISE_INCLUDED

float Hash2D(float2 p)
{
    float3 s = frac(float3(p.xyx) * .1031);
    s += dot(s, s.yzx + 33.33);
    return frac((s.x + s.y) * s.z);
}

float ValueNoise(float2 p)
{
    float2 cell = floor(p);
    float2 t = frac(p);
    t *= t * (3. - 2. * t);
    float a = lerp(Hash2D(cell), Hash2D(cell + float2(1, 0)), t.x);
    float b = lerp(Hash2D(cell + float2(0, 1)), Hash2D(cell + 1), t.x);
    return lerp(a, b, t.y);
}

#endif
