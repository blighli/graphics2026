#version 330 core
in vec2 q;
in float alpha,salt;
out vec4 color;
void main(){
    float d=length(q)+.08*sin(8.*q.x+salt)*cos(8.*q.y+salt);
    color=vec4(mix(vec3(.72,.783,.853),vec3(1.,.98,.90),smoothstep(-.6,.59,q.y)),alpha*(1.-smoothstep(.53,.79,d)));
}
