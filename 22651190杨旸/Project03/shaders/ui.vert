#version 330 core
layout(location=0) in vec2 position;
layout(location=1) in vec2 uv;
layout(location=2) in vec4 tint;
layout(location=3) in float kind;
flat out int drawType;
uniform vec2 viewport;
out vec2 coord;
out vec4 ink;
void main(){
    drawType=int(kind);
    coord=uv;
    ink=tint;
    gl_Position=vec4(position/viewport*vec2(2,-2)+vec2(-1,1),0,1);
}
