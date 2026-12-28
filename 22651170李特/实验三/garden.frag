#version 120
varying vec3 P,N;
varying vec4 paint;
uniform sampler2D shadow;
uniform vec3 eye, sun, rightS, upS, light, weather, clockData, lamps;
uniform int store, mirrored;
uniform sampler2D reflection;
uniform vec3 pixel;
vec3 ramp(vec3 a, vec3 b, vec3 c, vec3 d,float f){
 if(f>3.)return mix(d,a,f-3.);
 return mix(mix(a,b,clamp(f,0.,1.)),mix(c,d,clamp(f-2.,0.,1.)),clamp(f-1.,0.,1.));
}
float visibility(vec3 p){
 vec2 uv=vec2(dot(p,rightS),dot(p,upS))/20.+.5;
 if(max(abs(uv.x-.5),abs(uv.y-.5))>.495)return 1.;
 float z=.5-dot(p,sun)/60.-.0015;
 float v=0.;
 for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++)
    v+=step(z,texture2D(shadow,uv+vec2(float(i),float(j))*clockData.z).r);
 return v/9.;
}
vec3 bulb(vec3 pos,vec3 n,vec3 tint){
 vec3 d=pos-P;
 return tint*(.13+max(0.,dot(normalize(d),n)))/(1.+.20*dot(d,d));
}
void main(){
 if(store==2){gl_FragColor=vec4(.025,.067,.126,1.);return;}
 if(mirrored==1 && P.y<.015) discard;
 vec3 n=normalize(N),v=normalize(eye-P);
 float day=weather.x, wet=weather.y, season=weather.z, t=clockData.x;
 vec3 base=paint.rgb;
 int tag=int(paint.a*10.+.5);
 float winter=1.-smoothstep(0.,.72,abs(season-3.));
 if(tag==1) base*=ramp(vec3(1.1,.61,.75),vec3(.42,.85,.35),vec3(1.1,.36,.08),vec3(.88,.94,1.),season);
 if(tag==1){
   vec3 q=P*7.;
   float f=sin(q.x+sin(q.z*2.))+sin(q.y*2.+q.z)+cos(q.z*2.-q.x)+sin(dot(q,vec3(3,2,1)));
   float speckle=sin(dot(q,vec3(4,6,-5)))*cos(q.x*7.+sin(q.y*4.));
   base*=.91+.14*step(-.7,f)+.14*step(1.3,f+speckle);
   base+=vec3(.32,.26,.23)*step(1.7,f*.53+speckle);
 }
 if(tag==2) base*=ramp(vec3(.59,.85,.37),vec3(.29,.69,.39),vec3(.88,.60,.2),vec3(.88,.95,1.),season);
 if(tag==3){
    float wave=sin(P.z*33.+sin(P.x*3.+t)*1.8+t*2.)+sin(P.x*9.+P.z*22.+t);
    base=mix(vec3(.08,.47,.58),vec3(.39,.82,.82),.5+.2*wave);
    if(wave>1.78)base=vec3(.95);
 }
 if(store==0 && tag==10 && n.y>.65 && P.y>.2)base=mix(base,vec3(.94,.97,1),winter*.9);
 float h=max(0.,dot(n,sun)), vis=visibility(P+n*.034);
 if(tag==1)h=clamp(h+.18,0.,1.);
 float band=smoothstep(.09,.14,h)*(.65+.35*smoothstep(.58,.62,h))*vis;
 vec3 amb=mix(vec3(.24,.29,.49),vec3(.60,.66,.82),day)*(1.-wet*.22);
 vec3 direct=mix(vec3(.29,.36,.62),mix(vec3(1.1,.48,.21),vec3(1.,.91,.68),day),day);
 vec3 lighting=amb*(.8+.2*n.y)+light.x*direct*band*.71*(1.-wet*.72);
 lighting+=light.y*bulb(lamps,n,vec3(1.,.45,.14))*(1.45-day);
 lighting+=light.z*bulb(vec3(-4.,2.7,1.7),n,vec3(.55,.73,.96))*(1.35-day);
 vec3 c=base*lighting;
 if(store==1){
   float glow=1.-smoothstep(.0,1.27,P.z);
   c=mix(c,base*vec3(1.03,.926,.76),glow*.88);
   if(P.y>3.12 && P.y<4.13 && P.z>1.04)c=base*1.13;
   if(P.x>3.24 && P.y>3.6)c=base*1.23;
   if(P.z>.89 && P.z<1.04)c=base*1.01;

   c+=light.x*vis*vec3(.44,.36,.21)*smoothstep(.94,.96,dot(n,normalize(sun+v)));
   c+=vec3(.13,.21,.32)*pow(1.-abs(dot(n,v)),4.);
 }
 if(tag==7)c=mix(base*.29,base,day);
 if(tag==6)c=mix(vec3(1.,.72,.36),mix(vec3(.086,.24,.38),vec3(.5,.79,.92),smoothstep(1.8,3.,P.y)),day);
 if(tag==3){
    float glint=pow(max(0.,dot(normalize(vec3(-v.x,.22,-v.z)),sun)),36.);
    c+=vec3(1.,.65,.29)*glint*(.34+max(0.,sin(P.z*22.+t*2.+P.x*4.)));
 }
 if(tag==9)c=base;
 if(store==1 && P.z<.02)c=mix(c,vec3(.47,.62,.76),.08+.07*step(.78,sin((P.x+.46*P.y)*3.)));
 if(tag==8 || tag==5){
    vec2 coord=gl_FragCoord.xy*pixel.xy;
    float wave=sin(P.x*18.+P.z*16.)*sin(P.z*132.+cos(P.x*26.));
    float bump=sin(6.*P.z+sin(P.x*5.))*sin(P.x*27.+sin(P.z*61.));
    vec2 dist=vec2(.002*wave,.007*bump+.003*wave);
    vec3 ref=texture2D(reflection,coord+dist).rgb;
    for(int j=1;j<=5;j++){
       vec2 delta=vec2(0.,float(j)*.0026);
       ref+=texture2D(reflection,coord+dist+delta).rgb+texture2D(reflection,coord+dist-delta).rgb;
    }
    float gloss=(.35+.28*wet+.10*wave+.044*bump)*(tag==8?.52:1.);
    c=mix(c,ref/11.,gloss);
    c+=.024*wave;
 }
 if(tag==4) c=mix(base,base*vec3(1.3,1.1,.9),1.-day);
 vec3 fog=mix(vec3(.085,.13,.29),vec3(.78,.91,1.),day);
 fog=mix(fog,vec3(.45,.54,.68)*(.45+day*.55),wet);
 c=mix(c,fog,smoothstep(13.,95.-wet*30.,length(eye-P))*.83);
 gl_FragColor=vec4(c,1.);
}
