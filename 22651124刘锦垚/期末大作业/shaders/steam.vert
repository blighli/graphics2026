#version 330 core
uniform mat4 vp;
uniform vec3 up,right,center;
uniform float radius;
out vec2 uv;
void main() {
    uv=vec2(gl_VertexID&1,gl_VertexID>>1)*2.-1.;
    gl_Position=vp*vec4(center+radius*(uv.x*right+uv.y*up),1.);
}
