#version 330 core
in vec2 ndc;
out vec4 color;
uniform vec3 forwardDir, rightDir, upDir;
uniform vec2 halfSize;

float hash(vec2 p) {
    vec3 q=fract(p.xyx*vec3(0.1031,0.11369,0.13787));
    q+=dot(q,q.yzx+19.19);
    return fract((q.x+q.y)*q.z);
}
float ridge(float x,float period) {
    float f=fract(x);
    return mix(hash(vec2(mod(floor(x),period),period)),
               hash(vec2(mod(floor(x)+1.0,period),period)),f);
}
float range(float x) {
    return .63*ridge(x*32.,32.)+.22*ridge(x*94.,94.)+
           .10*ridge(x*252.,252.)+.05*ridge(x*560.,560.);
}
void main() {
    vec3 d=normalize(forwardDir+rightDir*ndc.x*halfSize.x+upDir*ndc.y*halfSize.y);
    float h=d.y;
    float u=atan(d.x,-d.z)/6.2831853;
    vec3 sky=mix(vec3(.34,.35,.64),vec3(.042,.081,.20),smoothstep(-.14,.11,h));
    sky+=vec3(.59,.235,.03)*exp(-pow(abs(h+.132)*10.,2.0));
    vec2 p=vec2(u*6.2831853,h)*83.;
    vec2 id=floor(p);
    vec2 offset=vec2(hash(id),hash(id+1.))*.72+.14;
    float stars=smoothstep(.76,1.,hash(id+.3))*exp(-230.*dot(fract(p)-offset,fract(p)-offset));
    sky+=vec3(.93,.9,.85)*stars*smoothstep(-.13,.04,h);
    // 月面与外层光晕，方向固定在世界坐标系。
    float md=length(d-normalize(vec3( .087,-.009,-1.)));
    sky+=vec3(.32,.34,.41)*exp(-md*18.);
    sky=mix(sky,vec3(1.,.946,.804),1.-smoothstep(.0305,.0316,md));
    for(int i=0;i<3;i++) {
        float t=float(i);
        float alt=-.216-.089*t+(.167+.026*t)*range(u+t*.217);
        vec3 tint=mix(vec3(.34,.355,.55),vec3(.067,.121,.215),t*.46);
        tint+=vec3(.1,.095,.16)*smoothstep(.0,.12,alt-h);
        sky=mix(sky,tint,smoothstep(-.001,.001,alt-h));
    }
    sky=mix(sky,vec3(.038,.069,.135),1.-smoothstep(-.61,-.25,h));
    color=vec4(sky*(1.-.13*dot(ndc,ndc)),1.);
}
