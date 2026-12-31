#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec4 color;
layout(location=3) in vec2 uv;
uniform mat4 model, vp, lightVP;
out vec3 P, N, albedo, shadow;
out vec2 st;
flat out int kind;
void main() {
    vec4 p=model*vec4(position,1.);
    P=p.xyz;
    N=mat3(model)*normal;
    shadow=(lightVP*p).xyz*.5+.5;
    albedo=color.bgr;
    kind=int(color.a*255.+.5);
    st=uv;
    gl_Position=vp*p;
}
