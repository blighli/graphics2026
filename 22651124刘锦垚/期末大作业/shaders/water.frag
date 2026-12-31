#version 330 core
uniform sampler2D reflection;
uniform vec2 resolution;
uniform vec3 eye,sun;
uniform float time,night;
in vec3 P;
out vec4 pixel;
float wave(vec2 p) {
    return sin(dot(p,vec2(.931,2.483))+time*1.71)*.38+
           sin(dot(p,vec2(-2.456,3.12))+time*1.91)*.29+
           cos(dot(p,vec2(1.513,5.773))-time*2.56)*.22+
           cos(dot(p,vec2(-1.77,8.331))+time*3.67)*.11;
}
void main() {
    vec3 V=normalize(eye-P);
    float w=wave(P.xz),w2=wave(P.zx+2.71);
    vec3 N=normalize(vec3(.087*w2,1.,.112*w));
    vec2 uv=gl_FragCoord.xy/resolution;
    vec3 mirror=texture(reflection,uv+vec2(.0039*w2,.0113*w)).rgb;
    float late=smoothstep(0.,.52,night),dark=smoothstep(.52,1.,night);
    vec3 lake=mix(mix(vec3(.047,.586,.634),vec3(.155,.475,.552),late),vec3(.035,.184,.332),dark);
    float fresnel=.27+.54*pow(1.-clamp(dot(V,N),0.,1.),3.);
    vec3 c=mix(lake,mirror,fresnel);
    c+=vec3(.052,.077,.065)*w*(1.-.55*night);
    float spec=pow(max(dot(normalize(sun+V),N),0.),380.);
    float sparkles=smoothstep(.766,.915,w)*smoothstep(-.25,.64,w2);
    c+=vec3(1.,.931,.717)*(spec*.87+.38*sparkles)*(1.-.66*dark);
    pixel=vec4(c,1.);
}
