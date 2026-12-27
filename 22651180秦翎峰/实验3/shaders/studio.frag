#version 330 core
in vec2 uv;
out vec4 frag;
void main(){
    float halo=exp(-3.5*dot(uv-.5,uv-.5));
    vec3 c=mix(vec3(.045,.069,.11),vec3(.32,.405,.46),halo);
    frag=vec4(c+vec3(.035,.018,.005)*(1.-uv.x),1);
}
