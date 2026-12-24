#version 330 core
uniform sampler2D atlas,thumbnail;
flat in int drawType;
in vec2 coord;
in vec4 ink;
out vec4 color;
void main(){
    if(drawType==2) {
        color=vec4(texture(thumbnail,coord).rgb*ink.rgb,ink.a);
        return;
    }
    if(drawType==3) {
        vec2 p=coord;
        color=vec4(mix(vec3(.047,.048,.057),vec3(.155,.151,.148),exp(-dot(p,p)*3.4)),1.);
        return;
    }
    float coverage=drawType==1 ? 1. : texture(atlas,coord).r;
    color=vec4(ink.rgb,ink.a*coverage);
}
