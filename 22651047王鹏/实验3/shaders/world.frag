#version 330 core
in vec3 world,N,base;
flat in int material;
out vec4 color;
uniform vec3 eye, sunDir, lights;
uniform sampler2DShadow shadowMap;
uniform mat4 lightVP,body;
uniform int hasLegs;
uniform vec3 soles[4];
float hash(vec2 p){
    vec3 p3=fract(vec3(p.xyx)*.1031);
    p3+=dot(p3,p3.yzx+33.33);
    return fract((p3.x+p3.y)*p3.z);
}
float noise(vec2 p){
    vec2 t=fract(p);p=floor(p);t=t*t*(3.-2.*t);
    return mix(mix(hash(p),hash(p+vec2(1,0)),t.x),mix(hash(p+vec2(0,1)),hash(p+1.),t.x),t.y);
}
float visible(vec3 n){
    vec3 p=(lightVP*vec4(world+n*.016,1)).xyz*.5+.5;
    if(any(greaterThan(abs(p-.5),vec3(.498))))return 1.;
    float s=0.;
    for(int i=0;i<4;i++)s+=texture(shadowMap,p+vec3((vec2(i%2,i/2)-.5)/1200.,-.0004));
    return s*.25;
}
float lantern(vec3 at,vec3 n){
    vec3 d=(body*vec4(at,1.)).xyz-world;
    return (.13+.87*max(dot(n,normalize(d)),0.))/(1.+dot(d,d)*1.52);
}
void main(){
    vec3 n=normalize(N),v=normalize(eye-world);
    if(dot(n,v)<0.)n=-n;
    vec3 paint=base;
    if(material==2){
        vec2 p=world.xz;
        float pattern=.63*noise(p*.38)+.24*noise(p*1.2)+.13*noise(p*6.);
        float path=abs(p.x-p.y*.34-2.6*sin(p.y*.29))+.42*noise(p*1.5);
        float trail=(1.-smoothstep(1.14,1.52,path))*smoothstep(-4.,1.,p.y);
        paint=mix(vec3(.22,.518,.28),vec3(.73,.817,.27),smoothstep(.2,.81,pattern));
        paint=mix(paint,mix(vec3(.82,.61,.38),vec3(1.,.88,.61),pattern),trail);
    }
    if(material==3||material==4)n=vec3(0,1,0);
    float diffuse=dot(n,sunDir);
    float sunlit=(.66*smoothstep(-.08,.05,diffuse)+.34*smoothstep(.48,.60,diffuse))*visible(n);
    float fill=.34+.66*max(dot(n,normalize(vec3(.75,.41,-.54))),0.);
    vec3 light=vec3(.37,.39,.485)+lights.x*sunlit*vec3(.62,.556,.415)
            +lights.y*fill*vec3(.195,.292,.32);
    float lamps=lantern(vec3(-2.42,7.88,2.01),n)+lantern(vec3(.99,7.88,2.01),n)
        +lantern(vec3(5.06,5.68,3.31),n)+lantern(vec3(-5.06,5.68,3.31),n);
    vec3 c=paint*light+lights.z*lamps*vec3(.95,.453,.095);
    if(material==1)c=mix(paint*.45,vec3(1.,.85,.425),lights.z);
    if(material==0)c+=vec3(.14,.11,.07)*smoothstep(.965,.984,dot(normalize(sunDir+v),n))*sunlit*lights.x;
    if(material==2||material==3){
        c*=mix(.63,1.,smoothstep(1.,6.25,length(world.xz-body[3].xz)));
        if(hasLegs==1){
            for(int i=0;i<4;++i){
                float contact=1.-smoothstep(.76,1.46,distance(world.xz,soles[i].xz));
                c*=1.-.56*contact*(1.-smoothstep(0.,.54,soles[i].y));
            }
        }
    }
    float fog=1.-exp(-.027*max(0.,length(eye-world)-32.));
    color=vec4(mix(c,vec3(.65,.837,.868),fog),1.);
}
