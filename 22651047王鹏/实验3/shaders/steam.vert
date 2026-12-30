#version 330 core
uniform mat4 vp;
uniform vec3 right,up;
uniform vec4 puffs[42];
out vec2 q;
out float alpha,salt;
void main(){
    int i=gl_VertexID/6,corner=gl_VertexID%6;
    const vec2 pts[6]=vec2[6](vec2(-1,-1),vec2(1,-1),vec2(1,1),vec2(-1,-1),vec2(1,1),vec2(-1,1));
    int j=i%3;
    float t=puffs[i].w;
    vec3 source=puffs[i].xyz;
    vec3 p=source+vec3(t*t*6.3+.19*sin(18.*t+j),t*4.75,.22*sin(t*13.+j));
    q=pts[corner];salt=float(i);
    alpha=.73*smoothstep(0.,.115,t)*(1.-smoothstep(.24,.95,t));
    float size=(.44+t*1.65)*(1.-.14*float(j));
    gl_Position=vp*vec4(p+(q.x*right+q.y*up)*size,1.);
}
