#version 330 core
in vec3 P, N, base, specular, emission;
in float power;
in vec4 shadowPos;
out vec4 color;
uniform vec3 eye, keyDir, lamps[7];
uniform float scale;
uniform bool keyOn, rimOn, lampsOn, useShadow;
uniform int style;
uniform sampler2DShadow depthMap;

// 以片段投影深度和附近九个采样点比较，用可见比例柔化阴影边缘。
float visibility(vec3 n) {
    vec3 p=shadowPos.xyz/shadowPos.w*.5+.5;
    float bias=max(.00035,.0015*(1.-abs(dot(n,keyDir))));
    vec2 texel=1./vec2(textureSize(depthMap,0));
    float v=0.;
    for(int i=-1;i<=1;i++) for(int j=-1;j<=1;j++)
        v+=texture(depthMap,vec3(p.xy+vec2(i,j)*texel,p.z-bias));
    return v/9.;
}
vec3 light(vec3 n,vec3 v,vec3 l,vec3 flux) {
    float diff=max(dot(n,l),0.);
    vec3 h=(v+l)/max(length(v+l),.0001);
    float gloss=pow(max(dot(n,h),0.),max(power,1.));
    return (base*base + specular*gloss)*diff*flux;
}
void main() {
    if(style==1) { color=vec4(.04,.087,.145,1.); return; }
    if(style==2) { color=vec4(.45,.89,.97,1.); return; }
    // 双面着色让穹顶内侧和外侧都能接受光照。
    vec3 v=normalize(eye-P), n=normalize(N);
    if(dot(n,v)<0.) n=-n;
    vec3 radiance=base*base*mix(vec3(.038,.051,.091),vec3(.16,.22,.42),.5+.5*n.y);
    if(keyOn) {
        float vis=useShadow?visibility(n):1.;
        radiance+=light(n,v,keyDir,vec3(1.17,.975,.835))*vis;
    }
    if(rimOn) {
        vec3 rim=normalize(vec3(.88,.29,-.49));
        radiance+=light(n,v,rim,vec3(.265,.58,1.16));
        radiance+=pow(1.-max(dot(v,n),0.),3.)*vec3(.065,.17,.33)*max(0.,dot(n,rim));
    }
    if(lampsOn) {
        radiance+=emission*vec3(1.,.73,.62);
        for(int i=0;i<7;i++) {
            vec3 delta=(lamps[i]-P)/scale;
            float d2=dot(delta,delta);
            float intensity=(i==6?1.46:1.22)/(.22+d2);
            radiance+=light(n,v,delta*inversesqrt(max(d2,1e-6)),vec3(1.,.365,.081)*intensity);
        }
    }
    // 镜头玻璃采用随视角变化的反射色。
    if(emission.b>emission.r && emission.b>.2) {
        float edge=pow(1.-max(dot(n,v),0.),2.);
        radiance=mix(vec3(.018,.066,.165),vec3(.045,.72,.94),.44+.26*n.y+edge);
        radiance+=vec3(1.4)*pow(max(dot(reflect(-v,n),keyDir),0.),44.);
    }
    // 近似胶片色调映射，再转到显示颜色空间。
    vec3 x=radiance*.89;
    vec3 mapped=clamp(x*(2.51*x+.03)/(x*(2.43*x+.59)+.14),0.,1.);
    color=vec4(pow(mapped,vec3(1./2.2)),1.);
}
