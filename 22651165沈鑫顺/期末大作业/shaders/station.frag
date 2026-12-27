#version 120
uniform bool sky;
uniform float time;
uniform sampler2D planet;
uniform vec3 enabled, keyDir, fillDir, rimDir;
varying vec3 point, eye, normal, diffuse, emission;
varying float gloss, solar;

float stars(vec2 coord) {
    vec2 cell = floor(coord);
    float seed = fract(sin(dot(cell, vec2(13.57, 57.89))) * 19345.23);
    vec2 center = 0.25 + 0.5 * fract(seed * vec2(127.2, 66.9));
    float d = length(fract(coord) - center);
    return step(.82, seed) * (1.0 - smoothstep(.012, .087, d)) * (seed-.81) * 4.0;
}

vec3 backdrop(vec3 ray) {
    vec2 sphere = vec2(atan(ray.x, -ray.z), asin(ray.y));
    vec3 space = vec3(.009,.021,.052) + vec3(.018,.045,.095)*max(0.0,-ray.y);
    space += vec3(.68,.8,1.0) * stars(sphere*83.0);
    // View the Earth from orbit. The ray origin is one unit above its centre.
    float radius = .861;
    float horizon = sqrt(1.0 - radius*radius);
    float h = ray.y + horizon;
    vec3 atmosphere = vec3(.12,.53,1.0);
    if (h > 0.0) return space + atmosphere * (.65*exp(-h*155.0)+.19*exp(-h*30.0));
    float distanceToSurface = -ray.y - sqrt(max(0.0, ray.y*ray.y - horizon*horizon));
    vec3 n = normalize(vec3(0,1,0) + ray * distanceToSurface);
    vec2 uv = vec2(.72 + time*.0007 + atan(n.x,-n.z)/6.283185, .1 + asin(n.y)/3.141593);
    vec3 ground = texture2D(planet, uv).rgb;
    float day = .21 + .55*max(dot(n, normalize(vec3(-.9,.5,-.25))), 0.0);
    vec3 earth = ground*vec3(.75,.9,1.0)*day + vec3(.006,.049,.103);
    return earth + atmosphere*(.33*exp(h*22.0) + .48*exp(h*250.0));
}

vec3 illuminate(vec3 n, vec3 v, vec3 l, vec3 tint, vec3 base) {
    float cosine = max(dot(n, l), 0.0);
    float specular = pow(max(dot(n, normalize(v+l)), 0.0), gloss);
    return tint * cosine * (base + specular * .52);
}

void main() {
    if (sky) {
        gl_FragColor = vec4(backdrop(normalize(point)), 1.0);
        return;
    }
    vec3 n = normalize(normal);
    vec3 v = normalize(-eye);
    vec3 base = diffuse;
    // Pattern in the undeformed OBJ frame, so the contacts follow each hinge.
    if (solar > .5) {
        vec2 panel = abs(point.x) < 2.3 ? point.xz : point.xy;
        vec2 cells = abs(fract(panel*vec2(7.5, 8.0)) - .5);
        vec2 w = min(vec2(.48), fwidth(panel)*8.0);
        vec2 grid = smoothstep(vec2(.465)-w*.45, vec2(.49)+w*.45, cells);
        base += vec3(.18,.24,.29) * max(grid.x,grid.y);
        base += vec3(.025,.055,.15) * cos(3.4*point.y+point.x);
    }
    vec3 color = base * vec3(.12,.15,.22) + emission;
    color += enabled.x * illuminate(n, v, keyDir, vec3(.97,.90,.79), base);
    color += enabled.y * illuminate(n, v, fillDir, vec3(.29,.40,.61), base);
    color += enabled.z * illuminate(n, v, rimDir, vec3(.56,.69,.89), base);
    gl_FragColor = vec4(color, 1.0);
}
