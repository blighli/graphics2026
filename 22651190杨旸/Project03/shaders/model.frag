#version 330 core
struct Light {
    vec3 position, tint;
    float power;
    vec3 axis;
    vec2 cone, falloff;
};
uniform Light lights[4];
uniform vec3 eye, kd, ks;
uniform float ns;
uniform vec2 weights;
uniform sampler2D albedo;
uniform bool textured;
in vec3 P, N;
in vec2 texCoord;
out vec4 color;

vec3 encodeSRGB(vec3 x) {
    return mix(1.055 * pow(x, vec3(1.0/2.4)) - 0.055,
               12.92*x, lessThanEqual(x, vec3(0.0031308)));
}

void main() {
    // 贴图已含原色，镈钟 MTL 的 Kd 为黑色，不能再相乘。
    vec3 base = textured ? texture(albedo, texCoord).rgb : kd;
    vec3 n = normalize(N), v = normalize(eye-P);
    vec3 ambient = weights.x * base;
    vec3 diffuse = vec3(0), specular = vec3(0);
    for (int i=0; i<4; ++i) {
        Light light = lights[i];
        if (light.power <= 0.0) continue;
        vec3 delta = light.position - P;
        float d = length(delta);
        if (d < 1e-6) continue;
        vec3 l = delta/d;
        float nl = dot(n,l);
        if (nl <= 0.0) continue;
        float attenuation = 1.0/(1.0 + light.falloff.x*d + light.falloff.y*d*d);
        // cone 存内外半角余弦，点光源的两个值均为 1。
        if (light.cone.x > light.cone.y)
            attenuation *= smoothstep(light.cone.y, light.cone.x, dot(-l,light.axis));
        vec3 energy = light.tint * light.power * attenuation;
        diffuse += base * energy * nl;
        vec3 h = normalize(l+v);
        float nh = clamp(dot(n,h), 0.0, 1.0);
        specular += energy * nl * ks * pow(nh, max(ns,1.0));
    }
    vec3 rgb = max(ambient + weights.y*diffuse + specular, vec3(0));
    // 按峰值等比压缩亮部，保留纹理色相。仅在输出时编码一次。
    float peak = max(rgb.r, max(rgb.g, rgb.b));
    if (peak > 0.78)
        rgb *= (1.0 - 0.22*exp(-(peak-0.78)/0.22))/peak;
    color = vec4(encodeSRGB(rgb), 1);
}
