#version 120
uniform sampler2D earth;
varying vec3 ray;

// Place the stars on a distant sphere so that they follow camera rotation.
float stars(vec3 p) {
    vec3 id = floor(p);
    float h = fract(sin(dot(id, vec3(45.58, 8.19, 17.13))) * 1243.51);
    float d = length(fract(p) - 0.5);
    return smoothstep(0.92, 1.0, h) * (1.0 - smoothstep(0.0, 0.26, d));
}

void main() {
    vec3 v = normalize(ray);
    vec3 center = normalize(vec3(-0.24, -1.0, 0.10));
    float b = dot(v, center);
    const float r = 0.812;
    float disc = b*b - (1.0 - r*r);
    float edge = b - sqrt(1.0 - r*r);
    vec3 blue = vec3(0.10, 0.42, 1.0);
    vec3 c = vec3(0.013, 0.026, 0.067);
    if (b > 0.0 && disc > 0.0) {
        vec3 n = normalize((b - sqrt(disc)) * v - center);
        vec3 globe = vec3(n.x, -n.z, n.y);
        vec2 uv = vec2(atan(globe.x, globe.z) / 6.283185 + 0.808,
                       0.5 - asin(clamp(globe.y, -1.0, 1.0)) / 3.141593);
        vec3 land = texture2D(earth, uv).rgb;
        float day = smoothstep(-0.25, 0.7, dot(n, normalize(vec3(0.3,0.75,0.6))));
        c = land * vec3(0.48,0.61,0.78) * (0.25 + 0.75 * day);
        c += blue * (0.06 + 0.38 * exp(-edge * 21.0));
    } else {
        c += vec3(0.75,0.85,1.0) * (0.85 * stars(197.0*v) + 0.45 * stars(336.0*v));
        c += blue * 0.09 * exp(edge * 16.0);
    }
    c += blue * 0.52 * exp(-abs(edge)*165.0)
       + vec3(0.65,0.72,0.83) * exp(-abs(edge)*520.0);
    gl_FragColor = vec4(c,1.0);
}
