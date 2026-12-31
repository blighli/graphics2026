#version 330 core
uniform mat4 vp;
out vec3 P;
void main() {
    vec2 q=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
    P=vec3(q.x*362.-107.,-6.,q.y*248.-35.);
    gl_Position=vp*vec4(P,1.);
}
