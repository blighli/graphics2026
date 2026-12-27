#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 kd;
layout(location=3) in vec3 ks;
layout(location=4) in vec3 ke;
layout(location=5) in float ns;
uniform mat4 viewProjection, lightVP;
out vec3 P, N, base, specular, emission;
out float power;
out vec4 shadowPos;
void main() {
    P=position;
    N=normal;
    base=kd;
    specular=ks;
    emission=ke;
    power=ns;
    shadowPos=lightVP*vec4(P,1.);
    gl_Position=viewProjection*vec4(P,1.);
}
