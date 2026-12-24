#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec2 uv;
layout(location=3) in float surface;
uniform mat4 vp,model;
out vec3 P,N;
out vec2 texCoord;
flat out int kind;
void main(){
    P=vec3(model*vec4(position,1));
    N=mat3(model)*normal;
    texCoord=uv;
    kind=int(surface);
    gl_Position=vp*vec4(P,1);
}
