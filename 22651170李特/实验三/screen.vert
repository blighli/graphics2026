#version 120
varying vec2 uv;
void main(){uv=gl_Vertex.xy;gl_Position=vec4(uv*2.-1.,0.,1.);}
