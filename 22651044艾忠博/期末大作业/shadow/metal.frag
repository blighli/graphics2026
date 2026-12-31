#version 120
varying vec3 n;
varying vec3 world;
varying vec3 local;
varying vec4 paint;
uniform vec3 glow;
uniform float clock;
uniform float power;
uniform float inkWash;

float hash(vec2 p)
{
    return fract(sin(dot(p, vec2(74.7, 175.3))) * 43758.5453);
}
float band(float x, float a, float sigma)
{
    float u = (x - a) / sigma;
    return exp(-u * u);
}
void main()
{
    vec3 N = normalize(n);
    if (N.z < 0.) N = -N;
    vec3 V = normalize(vec3((vec2(540., 390.) - world.xy) * .00064, 1.));
    vec3 L = normalize(vec3(.75, -1., .63));
    vec3 K = normalize(vec3(-.9, -.4, .64));
    vec3 H = normalize(V + L), R = reflect(-V, N);
    float m = paint.a;
    float fres = pow(1. - clamp(dot(N, V), 0., 1.), 2.4);
    float dif = max(dot(L, N), 0.);
    float key = pow(max(dot(H, N), 0.), 58.);
    float secondary = pow(max(dot(normalize(K + V), N), 0.), 36.);
    vec3 bronze = paint.rgb;
    float d = length(vec2(world.x - 848., world.y - 380.)) * .0013;
    float sweep = dot(R, vec3(.51, .85, .14)) + .0009 * world.y + .00057 * world.x;
    float a = band(sweep, .62, .11) + .55 * band(sweep, -.06, .14) + .9 * band(sweep, 1.59, .12);
    float environment = .18 + .62 * a + .22 * smoothstep(.4, .6, R.y);
    float etch = sin(.08 * local.y + .8 * sin(local.x * .063));
    vec2 uv = local.xy;
    float ink = hash(floor(uv * .79)) - .5;
    vec3 base = bronze * (.49 + .48 * dif + .28 * max(dot(N, K), 0.) + .31 * (1. - d));
    vec3 spec = mix(vec3(.95, 1., 1.), bronze * 1.26, m * .78);
    base = mix(base, bronze * (environment + .28 + .39 * dif), m * .78);
    base += spec * (.51 * key + .39 * secondary + .16 * fres);
    base += max(0., N.x) * glow * .16;
    base += vec3(.12, .3, .32) * max(-N.x, 0.) * .43;
    if (m < .55) {
        // 釉面底纹随裁片的局部坐标移动。
        float wave = sin(.32 * uv.y + 3. * sin(.095 * uv.x) + .05 * uv.x);
        float bright = band(wave, 1., .06);
        base += bronze * (.119 * etch + ink * .085) + vec3(.1, .067, .03) * bright;
        float stripe = band(world.x * .0022 - world.y * .0023, .01 + .19 * sin(clock * .52), .081);
        base += .18 * stripe * vec3(.94, 1., .99);
    } else {
        base += spec * (.22 * band(sweep, .79, .023) + .12 * band(sweep, 1.24, .08));
        base += (.026 * ink + .018 * etch) * bronze;
    }
    float rim = pow(1. - clamp(N.z, 0., 1.), 4.);
    base += glow * (power * .044 + rim * .12);
    base = mix(base, .79 + .21 * (1. - exp(-max(base - .79, 0.) * 4.76)), step(.79, base));
    gl_FragColor = vec4(mix(base, vec3(.16, .105, .094), inkWash), 1.);
}
