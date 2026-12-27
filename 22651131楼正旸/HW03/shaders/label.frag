#version 330 core
in vec2 uv;
out vec4 color;
uniform sampler2D overlay;
uniform float height;
void main() {
    color=texture(overlay,uv);
    float edge=min(uv.y,1.-uv.y)*height;
    color+=vec4(.012,.024,.064,.72)*(1.-color.a)*(1.-smoothstep(18.,94.,edge));
}
