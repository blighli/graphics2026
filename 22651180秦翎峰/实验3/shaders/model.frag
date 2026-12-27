#version 330 core
in vec3 P,N,albedo,params;
out vec4 frag;
uniform vec3 eye, lights;
const vec3 locations[3]=vec3[](vec3(-3,4,4),vec3(4,1,3),vec3(2,4,-3));
const vec3 colors[3]=vec3[](vec3(2.9,2.45,1.97),vec3(1.0,1.55,2.3),vec3(2.6,3.4,3.9));
float noise3(vec3 p){
    p=fract(p*.1031);
    p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
void main(){
    vec3 n=normalize(N),v=normalize(eye-P);
    if(dot(n,v)<0.)n=-n;
    vec3 base=albedo;
    if(params.z>1.5) base*=.74+.52*noise3(floor(P*120.));
    vec3 col=base*(.09+.07*n.y);
    for(int i=0;i<3;++i){
        vec3 delta=locations[i]-P;
        vec3 l=normalize(delta),h=normalize(v+l);
        float diff=max(dot(n,l),0.);
        float shine=pow(max(dot(h,n),0.),max(1.,params.y));
        vec3 radiance=lights[i]*colors[i]/(1.+.056*dot(delta,delta));
        col+=radiance*(base*diff+params.x*shine*step(.001,diff));
    }
    // Analytic coating and softbox reflections on the two front elements.
    if(abs(params.z-1.)<.2){
        vec2 uv=vec2(P.x,P.y-(P.y>-.15?.49:-.966))/.30;
        float r=length(uv);
        vec2 q=uv+v.xy*.36;
        col*=.08+.5*r;
        col+=lights.y*vec3(.01,.24,.32)*exp(-28.*abs(r-.79));
        col+=lights.x*vec3(.42,.66,.89)*exp(-dot((q-vec2(-.22,.53))*vec2(3,7),(q-vec2(-.22,.53))*vec2(3,7)));
        col+=lights.y*vec3(.18,.065,.31)*exp(-9.*length(q-vec2(.41,-.38)));
    }
    frag=vec4(pow(max(col,vec3(0))/(1.+col*.48),vec3(1./2.2)),1.);
}
