#version 330 core
in vec2 uv;
out vec4 color;
uniform vec3 forward,right,up;
uniform vec2 lens;
uniform float time;
float hash(vec2 p){
    vec3 q=fract(vec3(p.xyx)*.1031);
    q+=dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}
float noise(vec2 p){
    vec2 f=fract(p);f=f*f*(3.-2.*f);p=floor(p);
    return mix(mix(hash(p),hash(p+vec2(1,0)),f.x),mix(hash(p+vec2(0,1)),hash(p+1.),f.x),f.y);
}
float cloud(vec2 p){
    float v=0.,a=.55;
    for(int i=0;i<5;i++){
        v+=a*noise(p);p=mat2(1.75,1.14,-1.14,1.75)*p+3.54;a*=.49;
    }
    return v;
}
void main(){
    vec3 d=normalize(forward+right*uv.x*lens.x+up*uv.y*lens.y);
    float y=max(0.,d.y);
    vec3 c=mix(vec3(.85,.944,.935),vec3(.20,.68,.93),smoothstep(-.10,.27,y));
    c=mix(c,vec3(.075,.35,.75),smoothstep(.18,.66,y));
    vec2 p=d.xz/(y+.16)*1.74+vec2(.017*time+0.9,5.8);
    float f=cloud(p);
    float shade=smoothstep(.455,.625,cloud(p+vec2(.06,.14)));
    vec3 vapor=mix(vec3(1.,.995,.93),vec3(.79,.89,.974),shade*.86);
    c=mix(c,vapor,smoothstep(.535,.555,f)*smoothstep(.005,.10,y));
    vec2 h=normalize(d.xz+vec2(.0001))*4.;
    for(int i=0;i<3;i++){
        vec2 k=h+float(i)*2.7;
        float ridge=-.008-.032*float(i)+.10*noise(k)+.054*noise(k*3.)+.026*noise(k*7.3)+.009*noise(k*23.);
        vec3 mountain=mix(vec3(.54,.735,.82),vec3(.26,.57,.61),float(i)*.42);
        mountain+=.08*smoothstep(.14,.25,ridge-(ridge-y)*.8);
        if(d.y<ridge)c=mix(mountain,vec3(.80,.91,.89),.53*(1.-smoothstep(-.08,.195,d.y)));
    }
    c=mix(c,vec3(.53,.76,.78),1.-smoothstep(-.07,-.01,d.y));
    color=vec4(c,1.);
}
