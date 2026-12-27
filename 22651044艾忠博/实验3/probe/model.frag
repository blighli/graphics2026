#version 120
varying vec3 position, normal, shadowUV;
uniform sampler2DShadow shadowMap;
uniform float texel;
uniform vec3 eye, keyDir, lights;
uniform vec3 kd, ks, ke;
uniform float ns;
uniform bool lighting;

// Compare a 3 x 3 neighborhood of the depth map. Bias increases at grazing angles.
float visibility(float cosine) {
    vec3 p = shadowUV;
    p.z -= texel * (0.55 + 2.0 * (1.0 - cosine));
    float sum = 0.0;
    for (int i=-1; i<=1; ++i)
        for (int j=-1; j<=1; ++j)
            sum += shadow2D(shadowMap, p + vec3(float(i)*texel,float(j)*texel,0.0)).r;
    return sum / 9.0;
}

vec3 shade(vec3 n, vec3 v, vec3 l) {
    float diffuse = max(0.0, dot(n,l));
    vec3 h = v+l;
    h /= max(length(h),0.0001);
    float specular = pow(max(0.0,dot(n,h)), max(ns,1.0));
    return kd * diffuse + ks * specular * smoothstep(0.0,0.12,diffuse);
}

void main() {
    vec3 n = normalize(normal);
    vec3 v = normalize(eye-position);
    vec3 color = kd;
    if (lighting) {
        color = kd * vec3(0.15,0.17,0.23);
        if (lights.x > 0.0) {
            float cosine = max(dot(n,keyDir),0.0);
            color += vec3(1.15,1.05,0.90) * visibility(cosine) * shade(n,v,keyDir);
        }
        vec3 toFill = vec3(3.2,1.7,2.7) - position;
        float att = 1.0 / (1.0 + 0.045 * dot(toFill,toFill));
        color += lights.y * vec3(0.60,0.84,1.18) * att * shade(n,v,normalize(toFill));
        vec3 back = normalize(vec3(0.35,0.52,-1.0));
        color += lights.z * vec3(0.59,0.75,1.0) * shade(n,v,back);
        // Roll off bright reflections on the dish without clipping the full surface.
        vec3 peak = max(color - 0.68, vec3(0));
        color = min(color, vec3(0.68)) + 0.32 * peak / (peak + 0.32);
    }
    gl_FragColor = vec4(color + ke, 1.0);
}
