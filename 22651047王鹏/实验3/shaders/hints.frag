#version 330 core
in vec2 uv;
out vec4 color;
uniform sampler2D sheet;
uniform int block;
void main() {
    vec2 p = vec2(uv.x, -uv.y) * .5 + .5;
    vec2 pos = vec2(p.x, (float(block) + p.y) / 8.);
    float ink = texture(sheet, pos).r;

    // 只给文字和键帽轮廓描边，键帽内部与提示之间完全透明。
    vec2 stepUV = 1. / vec2(textureSize(sheet, 0));
    float edge = 0.;
    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x)
            edge = max(edge, texture(sheet, pos + vec2(x, y) * stepUV).r);
    float alpha = ink + (1. - ink) * edge * .72;
    color = vec4(mix(vec3(.035, .09, .14), vec3(1.), ink / max(alpha, .001)), alpha);
}
