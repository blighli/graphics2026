#version 410 core
in vec3 color,world;
in vec2 uv;
in vec4 shadowCoord;
in float depth;
out vec4 pixel;
uniform int flags,pointCount,hasMap;
uniform vec4 paint, fog;
uniform vec3 sky,ground,keyColor,keyDir,fillColor,fillDir;
uniform vec4 pointPos[8],pointRGB[8];
uniform float fogFar, bias, clockTime;
uniform sampler2DShadow shadowMap;
uniform sampler2D decal;
uniform bool hasShadows;

vec3 srgb(vec3 rgb) {
    return mix(1.055*pow(max(rgb,vec3(0.)),vec3(1./2.4))-.055,
               rgb*12.92,lessThanEqual(rgb,vec3(.0031308)));
}
float visibility() {
    vec3 p=shadowCoord.xyz/shadowCoord.w*.5+.5;
    if(any(lessThan(p, vec3(0.)))||any(greaterThan(p,vec3(1.))))return 1.;
    p.z+=bias;
    vec2 s=1./vec2(textureSize(shadowMap,0));
    float sum=0.;
    for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x)
        sum+=texture(shadowMap,p+vec3(vec2(x,y)*s*.84,0.));
    return sum/9.;
}
vec3 river(vec3 tint) {
    float y=world.z,x=world.x,t=clockTime;
    float q=sin(x*2.9+y*15.+t*1.4)+.65*sin(x*5.-y*31.+t*2.)+.41*cos(y*45.+x);
    vec3 v=tint*(.74+.33*smoothstep(-7.,4.,y)+q*.041);
    v+=smoothstep(1.68,2.11,q)*tint*.52;
    return v+vec3(.047,.07,.064)*(1.-smoothstep(-9.,-4.,y));
}
void main() {
    vec4 col=paint;
    if ((flags&512)!=0)col.rgb*=color;
    if(hasMap!=0)col*=texture(decal,vec2(uv.x,1.-uv.y));
    if((flags&64)!=0) {
        pixel=vec4(srgb(river(col.rgb)),1.);
        return;
    }
    if((flags&1)==0) {
        vec3 N=normalize(cross(dFdx(world), dFdy(world)));
        float lit=max(dot(N,keyDir),0.);
        if(lit>0. && hasShadows && (flags&4)!=0)lit*=visibility();
        vec3 irradiance=mix(ground,sky,N.y*.5+.5)+keyColor*lit+fillColor*max(0.,dot(N,fillDir));
        for(int i=0;i<pointCount;i++) {
            vec3 d=pointPos[i].xyz-world;
            float r=max(.0001,length(d));
            float fade=pointPos[i].w>0.?clamp(1.-pow(r/pointPos[i].w,4.),0.,1.):1.;
            irradiance+=pointRGB[i].rgb*max(dot(N,d)/r,0.)*fade*fade/max(pow(r,pointRGB[i].w),.01);
        }
        col.rgb*=irradiance*.31830988618;
    }
    col.rgb=srgb(col.rgb);
    if(fogFar>fog.w && (flags&2048)==0)
        col.rgb=mix(col.rgb,srgb(fog.xyz),smoothstep(fog.w,fogFar,depth));
    pixel=col;
}
