#version 410 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 vertexColor;
layout(location=2) in vec2 mapUV;
layout(location=3) in vec3 normal;
layout(location=4) in vec4 seed;
uniform vec4 wind; // elapsed seconds, player x, player z, fall speed
uniform mat4 model, view, projection, lightVP;
uniform int flags;
uniform float normalBias;
out vec3 color,world;
out vec2 uv;
out vec4 shadowCoord;
out float depth;
// The particles share a draw call and wrap around a moving volume.
// Rotation order matches the authoring scene's XYZ Euler angles.
vec3 weather(vec3 p) {
    bool rain=wind.w>5.;
    float t=wind.x, r=seed.w;
    float y=mod(seed.y-t*wind.w,12.);
    float sway=rain ? .14*y : sin(t+r);
    vec3 offset=vec3(wind.y+mod(seed.x-wind.y+sway,32.)-16.,y,
                     wind.z+mod(seed.z-wind.z,29.)-12.);
    if(wind.w<1.)p.y*=.35;
    vec3 e=rain ? vec3(0.,0.,-.14) : vec3(t+r,2.*t+r,r);
    vec3 c=cos(e), s=sin(e);
    p.xy=mat2(c.z,s.z,-s.z,c.z)*p.xy;
    p.xz=mat2(c.y,-s.y,s.y,c.y)*p.xz;
    p.yz=mat2(c.x,s.x,-s.x,c.x)*p.yz;
    return p+offset;
}
void main() {
    vec3 local=(flags&8192)!=0 ? weather(position) : position;
    vec4 p=model*vec4(local,1.);
    vec4 v=view*p;
    if ((flags&128)!=0) {
        v=view*model[3];
        v.xy+=position.xy*vec2(length(model[0].xyz),length(model[1].xyz));
    }
    world=p.xyz;
    depth=-v.z;
    gl_Position=projection*v;
    color=vertexColor;
    uv=mapUV;
    vec3 n=mat3(model)*normal;
    n*=inversesqrt(max(1e-14,dot(n,n)));
    shadowCoord=lightVP*vec4(p.xyz+normalBias*n,1.);
}
