#version 120
varying vec2 uv;
uniform sampler2D paper;
uniform sampler2D shadow;
uniform sampler2D target;
uniform sampler2D selection;
uniform float picked;
uniform float guide;
uniform float clock;
uniform float ending;
uniform float vanish;
uniform vec3 accent;
uniform float pixel;

float edge(vec2 p)
{
    vec2 dx = vec2(pixel * 2.5, 0.), dy = dx.yx;
    float c = texture2D(target, p).r;
    float x1 = texture2D(target, p + dx).r, x2 = texture2D(target, p - dx).r;
    float y1 = texture2D(target, p + dy).r, y2 = texture2D(target, p - dy).r;
    return max(c, max(max(x1, x2), max(y1, y2))) - min(c, min(min(x1, x2), min(y1, y2)));
}
float ink(vec2 p)
{
    vec2 dx = vec2(pixel * 1.2, 0.), dy = dx.yx;
    return (.32 * texture2D(shadow, p).r +
            .135 * (texture2D(shadow, p + dx).r + texture2D(shadow, p - dx).r +
                    texture2D(shadow, p + dy).r + texture2D(shadow, p - dy).r) +
            .035 * (texture2D(shadow, p + dx + dy).r + texture2D(shadow, p - dx + dy).r +
                    texture2D(shadow, p + dx - dy).r + texture2D(shadow, p - dx - dy).r));
}

void main()
{
    vec2 q = 2. * uv - 1.;
    float r = length(q);
    if (r > 1.) discard;
    vec3 col = texture2D(paper, uv).rgb;
    float light = .04 * sin(q.x * 9. + clock * .38 - q.y * 2.) + .018 * cos(q.y * 36. + clock * .42);
    col *= 1. + .04 * (1. - r * r) + light - .18 * smoothstep(.77, 1., r);
    float mark = texture2D(target, uv).r;
    float border = edge(uv) * guide;
    col = mix(col, vec3(.55, .26, .079), mark * .205 * guide);
    col = mix(col, vec3(.95, .71, .29), border * .55);
    float sh = ink(uv) * (1. - vanish);
    float penumbra = texture2D(shadow, uv + vec2(.004, .006)).r * (1. - vanish);
    col *= 1. - .22 * penumbra;
    vec3 dark = vec3(.098, .064, .085) + .067 * vec3(1.6, 1., .77) * (1. - smoothstep(.1, .64, uv.y));
    dark += accent * (.018 + .04 * ending);
    col = mix(col, dark, sh * .987);
    col = mix(col, mix(vec3(.67, .29, .095), vec3(1., .82, .40), sh), border * .85);
    float hit = texture2D(selection, uv).r * picked;
    col = mix(col, vec3(.69, .19, .035) + .25 * accent * (.52 + .48 * sin(18. * q.y + clock * 2.)),
              hit * .93);
    float fresnel = 4. * sh * (1. - sh);
    col += ending * fresnel * vec3(.84, .57, .19) * (.59 + .38 * sin(q.y * 9. + clock * 2.3));
    col += ending * (1. - r) * vec3(.07, .041, .013);
    gl_FragColor = vec4(col, 1.);
}
