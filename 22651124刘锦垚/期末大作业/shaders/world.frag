#version 330 core
in vec3 P,N,albedo,shadow;
in vec2 st;
flat in int kind;
out vec4 pixel;
uniform vec3 sun,eye,head,heading,coach,coachDir;
uniform float night;
uniform bool mirror;
uniform sampler2DShadow depthMap;
uniform sampler2D signs;

float visibility(float nl) {
    vec2 edge=abs(shadow.xy-.5);
    float fade=smoothstep(.395,.495,max(edge.x,edge.y));
    if(fade>=1. || nl<.002 || shadow.z>1. || shadow.z<0.) return 1.;
    vec2 d=.64/vec2(textureSize(depthMap,0));
    float z=shadow.z-max(.000052,.00032*(1.-nl));
    float a=texture(depthMap,vec3(shadow.xy+d,z))+texture(depthMap,vec3(shadow.xy-d,z));
    float b=texture(depthMap,vec3(shadow.xy+vec2(d.x,-d.y),z))+texture(depthMap,vec3(shadow.xy+vec2(-d.x,d.y),z));
    return mix((a+b)*.25,1.,fade);
}
float grain(vec2 p) {
    vec3 a=fract(vec3(p.xyx)*.1031);
    a+=dot(a,a.yzx+33.33);
    return fract((a.x+a.y)*a.z);
}
float pool(vec3 p,vec3 n) {
    vec3 l=p-P;
    return max(dot(n,normalize(l)),0.)/(1.+.081*dot(l,l));
}
float contact(vec3 p,vec3 dir,float halfLen) {
    vec3 v=P-p;
    float x=max(abs(dot(v,dir))-halfLen,0.);
    float y=dot(v,vec3(dir.z,0.,-dir.x));
    return 1.-smoothstep(.35,2.1,length(vec2(x,y)));
}
void main(){
    if(mirror && P.y< -6.) discard;
    vec3 v=eye-P;
    float dist=length(v);
    v/=max(dist,.001);
    vec3 n=normalize(N);
    if(dot(n,v)<0.) n=-n;
    float up=clamp(n.y*.5+.5,0.,1.);
    float nl=max(dot(n,sun),0.);
    float nv=max(dot(n,v),0.);
    float warm=smoothstep(0.,.52,night),dark=smoothstep(.52,1.,night);
    float lamps=smoothstep(.22,.86,night);
    vec3 color=albedo;
    if(kind==5) color=texture(signs,st).rgb;
    if(kind>=6 && kind<=8 && dist<50.) {
        vec2 uv=P.xz+P.y*vec2(.24,.57);
        float grainy=grain(floor(uv*15.))-.5;
        if(kind==8) grainy+=.55*sin(47.*uv.y+2.*sin(uv.x*3.1));
        color*=1.+grainy*.064*(1.-smoothstep(12.,50.,dist));
    }
    float sunlit=visibility(nl);
    vec3 amb=mix(vec3(.499,.448,.408),vec3(.729,.787,.865),up);
    amb*=mix(mix(vec3(1.),vec3(1.,.812,.812),warm),vec3(.405,.541,.756),dark);
    vec3 key=mix(mix(vec3(.481,.428,.327),vec3(.648,.33,.138),warm),vec3(.241,.275,.319),dark);
    vec3 shade=amb+key*sunlit*nl;
    if(kind==9) shade+=vec3(.078,.067,.018)*(1.-dark)*sunlit;
    if(P.y<.61) {
        float ao=max(contact(head-heading*4.4,heading,4.4),contact(coach,coachDir,4.58));
        shade*=1.-ao*.48*smoothstep(-.8,0.,P.y);
    }
    if(lamps>.001 && kind!=10) {
        vec3 toP=P-head;
        float cone=smoothstep(.892,.972,dot(normalize(toP),heading-vec3(0.,.159,0.)));
        float spot=cone*2.27/(1.+.0047*dot(toP,toP));
        float near=pool(head+heading*.11,n)+.41*pool(coach+vec3(0.,3.,0.),n);
        vec3 station=abs(P.z-44.)<30.?vec3(65.,4.52,40.5):
                     (P.z< -44.?vec3(0.,4.52,-62.5):vec3(0.,4.52,-25.5));
        station.x+=clamp(round((P.x-station.x)/6.),-3.,3.)*6.;
        float platform=pool(station,n);
        shade+=lamps*vec3(1.,.662,.313)*(spot+.69*near+platform*1.46);
    }
    vec3 c=color*shade;
    if(kind==1 || kind==2 || kind==3) {
        vec3 refl=reflect(-v,n);
        float fres=pow(1.-nv,3.);
        float spec=pow(max(0.,dot(normalize(v+sun),n)),kind==1?62.:111.);
        vec3 env=mix(vec3(.065,.056,.03),vec3(.49,.717,.826),smoothstep(-.13,.61,refl.y));
        env+=vec3(.443,.31,.152)*pow(1.-abs(refl.y),8.);
        env*=1.-.61*dark;
        c=mix(c,env,min(.765,.044+fres*.47+(kind==3?.34:kind==1?.098:0.)));
        c+=key*sunlit*spec*(kind==1?1.29:.91);
        if (kind==3) c=mix(c,vec3(1.,.698,.276),lamps*.92);
    }
    if(kind==4) c=color*1.16;
    if(kind==5) c=color*(.92+.11*nl);
    if(kind==10) c=mix(mix(vec3(1.,.973,.88),vec3(1.,.676,.49),warm),
                       vec3(.165,.248,.397),dark)*(.82+up*.18);
    if(kind==11) c=mix(vec3(1.,.835,.523),vec3(1.,.97,.734),lamps);
    // 远处使用分层的空气透视，远山趋向天际线颜色。
    vec3 haze=mix(mix(vec3(.805,.916,.904),vec3(.986,.678,.51),warm),
                  vec3(.172,.286,.451),dark);
    float aerial=1.-.81*smoothstep(32.,152.,abs(eye.y));
    float fog=1.-exp(-pow(max(dist-19.,0.)*.00418*aerial,1.34));
    if(kind==10) fog*=.275;
    if(P.y>22. && kind!=10) fog*=.86;
    c=mix(c,haze,clamp(fog,0.,.926));
    pixel=vec4(c,1.);
}
