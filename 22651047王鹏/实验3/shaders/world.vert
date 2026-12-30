#version 330 core
layout(location=0) in vec3 position;
layout(location=1) in vec3 normal;
layout(location=2) in vec3 albedo;
layout(location=3) in float kind;
uniform mat4 model, vp;
uniform int banner;
uniform int hasLegs;
uniform vec3 soles[4];
uniform float time;
out vec3 world, N, base;
flat out int material;
void main(){
    world=(model*vec4(position,1)).xyz;
    if(banner==1){
        float t=position.x+.63;
        world.z+=t*.13*sin(t*4.-time*4.);
        world.y+=t*.055*sin(t*3.-time*3.);
    }
    material=int(kind+.5);
    if(material==3||material==4){
        float sway=.038*sin(position.x*.82+position.z*.66+time*1.85);
        world.x+=sway;
        // 脚掌附近的草叶在落脚时压低，抬脚后恢复。
        if(hasLegs==1){
            for(int i=0;i<4;++i){
                float nearFoot=1.-smoothstep(.94,1.36,distance(world.xz,soles[i].xz));
                world.y-=.34*nearFoot*(1.-smoothstep(.0,.32,soles[i].y));
            }
        }
    }
    N=mat3(model)*normal;
    base=albedo;
    gl_Position=vp*vec4(world,1);
}
