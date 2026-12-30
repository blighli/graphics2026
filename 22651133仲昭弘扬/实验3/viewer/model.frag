#version 120
varying vec3 p, normal, eye, albedo;
varying vec4 finish;
uniform vec3 enabled;
uniform int pass;

vec3 illuminate(vec3 n, vec3 v, vec3 l, vec3 power) {
    float facing = max(dot(n, l), 0.0);
    vec3 h = normalize(v + l);
    float shine = pow(max(dot(n, h), 0.0), max(finish.w, 1.0));
    return power * facing * (albedo + finish.rgb * shine * 3.5);
}

const vec3 lamp = vec3(-1.8, -.04, 3.22);
const vec3 key = vec3(-0.6, 0.88, 0.62);

float skylight() {
    vec2 hit = p.xz + key.xz * ((7.0-p.y)/key.y);
    vec2 edge = abs(hit - vec2(-4.77,4.93)) - vec2(5.0,4.5);
    return 1.0 - smoothstep(-.35,.35,max(edge.x,edge.y));
}

vec3 hangarColor() {
    if (finish.x > .5) {
        float on = finish.x < 1.5 ? enabled.x : (finish.x < 2.5 ? enabled.y : enabled.z);
        return albedo * (.12 + .88 * on);
    }
    vec3 paint = albedo;
    if (abs(p.y + 1.5) < .002) {
        vec2 edge = abs(p.xz) - vec2(4.85,3.8);
        float border = max(edge.x,edge.y);
        float aa = max(.0001, .55 * fwidth(border));
        float stripe = 1.0 - smoothstep(.028-aa, .028+aa, abs(border));
        paint = mix(paint, vec3(.87,.61,.19), stripe);
    }
    vec3 delta = lamp-p;
    float spot = max(dot(normal,normalize(delta)),0.0)/(1.0+dot(delta,delta));
    vec3 light = vec3(.29,.32,.36);
    light += enabled.x * vec3(.69,.55,.38) * skylight() * max(normal.y,0.0);
    light += enabled.y * vec3(.32,1.28,2.7) * spot;
    light += enabled.z * vec3(.10,.13,.17) * smoothstep(0.0,13.0,-p.z);
    return paint * light;
}

void main() {
    if (pass == 1) {
        gl_FragColor = vec4(hangarColor(),1.0);
        return;
    }
    if (pass == 2) {
        gl_FragColor = vec4(.025,.035,.055,.54 * skylight());
        return;
    }
    vec3 n = normalize(normal);
    vec3 v = normalize(eye - p);

    vec3 fill = lamp - p;
    vec3 rim = normalize(vec3(0.15, 0.32, -1.0));

    vec3 rgb = albedo * 0.008;
    rgb += enabled.x * illuminate(n, v, normalize(key), vec3(1.44, 1.02, 0.63));
    rgb += enabled.y * illuminate(n, v, normalize(fill),
        vec3(0.82, 3.45, 8.3) / (1.0 + dot(fill, fill)));
    rgb += enabled.z * illuminate(n, v, rim, vec3(0.52, 0.60, 0.78));

    vec3 r = reflect(-v, n);
    float panel = smoothstep(0.52, 0.65, r.y) + 0.45 * smoothstep(0.92, 0.98, abs(r.x));
    vec3 studio = enabled.x * vec3(0.42, 0.36, 0.29) + enabled.y * vec3(0.35, 1.1, 2.4) / (1.0 + dot(fill,fill));
    rgb += finish.rgb * studio * (0.06 + panel);
    gl_FragColor = vec4(pow(rgb / (rgb + vec3(0.65)), vec3(0.5)), 1.0);
}
