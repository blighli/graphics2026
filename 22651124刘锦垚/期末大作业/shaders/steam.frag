#version 330 core
in vec2 uv;
uniform float phase,opacity,night;
uniform int style;
out vec4 pixel;
float hash(vec2 p) {
    vec3 a=fract(vec3(p.xyx)*.1031);
    a+=dot(a,a.yzx+33.33);
    return fract((a.x+a.y)*a.z);
}
float noise(vec2 p){
    vec2 f=fract(p),j=floor(p);
    f=f*f*(3.-2.*f);
    return mix(mix(hash(j),hash(j+vec2(1,0)),f.x),
               mix(hash(j+vec2(0,1)),hash(j+vec2(1,1)),f.x),f.y);
}
void main(){
    float r=length(uv);
    if(r>=1.) discard;
    if(style>0) {
        vec3 c=style==1 ? vec3(1.,.758,.258) : style==2 ? vec3(.123,1.,.49) : vec3(1.,.093,.023);
        pixel=vec4(c,opacity*pow(1.-r,2.67));
        return;
    }
    vec2 p=uv*2.+phase;
    float f=noise(p)*.46+noise(p*2.9)*.34+noise(p*7.7)*.20;
    float a=(1.-smoothstep(.074,.95,r+(f-.5)*.585))*opacity;
    vec3 color=mix(vec3(1.,.988,.93),vec3(.651,.708,.824),night);
    pixel=vec4(color*(.916+.14*f+uv.y*.077),a);
}
