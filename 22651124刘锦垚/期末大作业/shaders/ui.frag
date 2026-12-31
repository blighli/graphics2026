#version 330 core
in vec2 uv;
out vec4 pixel;
uniform sampler2D overlay;
void main() { pixel=texture(overlay,vec2(uv.x,1.-uv.y)); }
