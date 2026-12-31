#version 330 core
in vec3 worldPos;
in vec3 worldNormal;
out vec4 color;

uniform vec3 uKd, uKs, uKe;
uniform float uNs;
uniform vec3 uEye, uKey, uCabLamp;
uniform vec4 uOn;                   // 主光、补光、轮廓光、驾驶室灯
uniform mat4 uShadowVP, uView, uProj;
uniform sampler2D uShadow, uDepth;
uniform vec2 uSize;
uniform int uPass;
uniform bool uWire, uOcclusion;
uniform int uGrain;                 // 1 木纹，2 金属

float noise(vec2 p) {
    vec3 v = fract(vec3(p.xyx) * .1031);
    v += dot(v, v.yzx + 33.33);
    return fract((v.x+v.y)*v.z);
}

vec3 displayRGB(vec3 x) {
    // 保留高光层次，最后做显示器的伽马校正。
    x = max(x, vec3(0.0));
    vec3 mapped = (x * (2.51 * x + .03)) / (x * (2.43 * x + .59) + .14);
    return pow(clamp(mapped, 0.0, 1.0), vec3(1.0/2.2));
}

float visibility(vec3 n) {
    vec4 p = uShadowVP * vec4(worldPos + n * .004, 1.0);
    vec3 q = p.xyz / p.w * .5 + .5;
    if (any(lessThan(q, vec3(0))) || any(greaterThan(q, vec3(1)))) return 1.;
    float bias = .0002 + .00046 * (1.0 - max(dot(n, uKey), 0.0));
    vec2 delta = 1.0 / vec2(textureSize(uShadow, 0));
    float sum = 0.;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y) {
            float z = texture(uShadow, q.xy + vec2(x,y)*delta).r;
            sum += step(q.z-bias, z);
        }
    return sum / 9.;
}

// 由透视投影的深度还原观察空间位置，邻域内朝向表面上方的采样点会遮挡环境光。
vec3 reconstruct(vec2 uv) {
    uv = (floor(uv*uSize)+.5) / uSize;
    float z = texture(uDepth, uv).r * 2.-1.;
    float dist = uProj[3][2] / (z + uProj[2][2]);
    vec2 scale = vec2(uProj[0][0], uProj[1][1]);
    return vec3((uv * 2.-1.) / scale, -1.) * dist;
}

float ambientVisibility(vec3 n, vec2 uv) {
    if (!uOcclusion) return 1.;
    vec3 p = (uView * vec4(worldPos, 1.)).xyz;
    vec3 normal = mat3(uView) * n;
    vec2 radius = min(vec2(.22), .26 * vec2(uProj[0][0],uProj[1][1]) / (-p.z));
    float occ = 0.;
    float spin = noise(floor(gl_FragCoord.xy)) * 6.283;
    for (int i=0; i<20; ++i) {
        float a = spin + float(i)*2.4;
        float s = (float(i)+1.6)/21.;
        vec2 at = uv + vec2(cos(a), sin(a)) * radius * s * s;
        vec3 v = reconstruct(at) - p;
        float d = max(length(v), .004);
        occ += max(0., (dot(normal, v)-.002)/d - .045) * (1.-smoothstep(.05,.63,d));
    }
    return clamp(1. - occ * .157, .18, 1.);
}

vec3 light(vec3 n, vec3 v, vec3 l, vec3 radiance, vec3 kd) {
    float diffuse = max(dot(n,l), 0.);
    vec3 h = normalize(l+v);
    float spec = pow(max(dot(n,h),0.), uNs);
    return radiance * (kd * diffuse + uKs * spec * smoothstep(0., .18, diffuse));
}

// 用连续的亮带模拟金属漆在摄影棚里反射出的长条柔光。
vec3 studioReflection(vec3 r) {
    float h = r.y + .18*r.x;
    float band = smoothstep(.105,.164,h) * (1.-smoothstep(.24,.40,h));
    float top = smoothstep(.62,.94,r.y);
    float window = smoothstep(.83,1.,dot(r,normalize(vec3(-.82,.3,-.51))));
    float edge = 1.-smoothstep(.008,.10,abs(h+.32));
    return vec3(.65,.82,1.) * (.49*band + .42*top) + vec3(.99,.81,.63)*(.76*window+.16*edge)
         + vec3(.013,.022,.035);
}

void main() {
    vec2 uv = gl_FragCoord.xy / uSize;
    vec2 pos = uv - vec2(.48,.56);
    float haze = exp(-3.9*dot(pos,pos));
    vec3 backdrop = mix(vec3(.004,.009,.016), vec3(.061,.11,.132), haze);
    if (uPass == 2) {
        color = vec4(displayRGB(backdrop), 1.);
        return;
    }
    if (uWire && uPass == 0) {
        color = vec4(.94, .81, .44, 1.);
        return;
    }
    vec3 n = normalize(worldNormal);
    if (!gl_FrontFacing) n = -n;
    vec3 v = normalize(uEye-worldPos);
    float ao = ambientVisibility(n, uv);
    float shadow = uOn.x > 0. ? visibility(n) : 1.;
    if (uPass == 1) {
        float pool = exp(-dot(worldPos.xz,worldPos.xz) * .025);
        float soft = exp(-.17*worldPos.z*worldPos.z - .003*pow(abs(worldPos.x),4.));
        vec3 floorRGB = vec3(.029,.046,.064) * (.40 + pool*1.24) *
                        (.46+.68*shadow*uOn.x) * (1.-.64*soft) * ao;
        vec3 base = mix(floorRGB, backdrop, smoothstep(5.8,16.,length(worldPos.xz)));
        color = vec4(displayRGB(base), 1.);
        return;
    }

    vec3 kd = uKd;
    if (uGrain == 1) {
        float grain = sin(126.*worldPos.x + 3.*sin(worldPos.z*1.9) + worldPos.z*5.);
        kd *= .96 + .09*grain + .14*noise(floor(worldPos.xz*vec2(220.,12.)));
    }
    float metal = smoothstep(.29,.80,uKs.r);
    kd *= mix(.76,.37,metal);
    vec3 fill = vec3(2.81, 2.27, 5.01) - worldPos;
    vec3 rim = vec3(.34, 3.8, -4.5) - worldPos;
    vec3 lamp = uCabLamp - worldPos;
    vec3 direct = light(n, v, uKey, vec3(1.66,1.42,1.16), kd) * shadow * uOn.x;
    direct += light(n, v, normalize(fill), vec3(.92,1.49,2.02), kd)
              * uOn.y / (1.+.043*dot(fill,fill));
    direct += light(n, v, normalize(rim), vec3(5.35,3.19,1.52), kd)
              * uOn.z / (1.+.033*dot(rim,rim));
    direct += light(n, v, normalize(lamp), vec3(2.1,1.24,.6), kd)
              * uOn.w / (1.+5.2*dot(lamp,lamp));
    vec3 sky = mix(vec3(.036,.041,.058), vec3(.136,.163,.201), n.y*.5+.5);
    float grazing = pow(1.-clamp(dot(n,v),0.,1.), 4.);
    vec3 env = studioReflection(reflect(-v,n)) * (uKs*(.42+metal) + .28*grazing);
    if (uGrain == 2) env *= .95 + .1*noise(gl_FragCoord.xy);
    vec3 result = (sky*kd + env)*ao + direct*(.14+.86*ao) + uKe;
    color = vec4(displayRGB(result), 1.);
}
