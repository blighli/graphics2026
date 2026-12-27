#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 color;
layout(location=3) in vec3 surface;
uniform mat4 vp;
out vec3 P,N,albedo,params;
void main(){
    P=position;
    N=normal;
    albedo=color;
    params=surface;
    gl_Position=vp*vec4(P,1);
}
