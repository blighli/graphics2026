#version 120
varying vec2 uv;
uniform sampler2D rgb,depth;
uniform vec3 pixel,weather,front,side,up,sun;
uniform int sky;
float hash(vec2 p){return fract(sin(dot(p,vec2(12.9898,78.233)))*43758.5453);}
float noise(vec2 p){
 vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
float fbm(vec2 p){
 float a=.51, f=0.;
 for(int i=0;i<7;i++){
    f+=noise(p)*a;
    p=mat2(1.69,1.27,-1.27,1.69)*p+vec2(23.1,7.4);
    a*=.51;
 }
 return f;
}
vec3 heavens(vec3 d){
 float y=max(.0,d.y),day=weather.x,cloudy=weather.y,t=pixel.z;
 float dusk=1.-smoothstep(.0,.52,abs(day-.53));
 float h=1.-exp(-y*4.5);
 vec3 blue=mix(vec3(.77,.95,1.),vec3(.035,.31,.81),h);
 vec3 night=mix(vec3(.27,.29,.62),vec3(.015,.024,.15),h);
 vec3 late=mix(vec3(1.,.57,.285),vec3(.16,.16,.54),smoothstep(.05,.56,y));
 vec3 c=mix(mix(night,blue,day),late,dusk);
 float r=length(d-sun);
 vec2 az=vec2(atan(d.x,-d.z),d.y);
 vec2 st=az*350.;
 float stars=step(.982,hash(floor(st)))*(1.-smoothstep(0.,.25,length(fract(st)-.5)));
 c+=(1.-day)*(1.-dusk)*vec3(stars+pow(fbm(az*8.),5.)*.27);
 // Thin high cirrus and two sunlit banks of cumulus.
 vec2 p=d.xz/(.08+y)*vec2(1.42,1.86)+vec2(1.5+t*.018,3.);
 float veil=fbm(p*vec2(.91,4.8));
 c+=vec3(.34,.35,.4)*smoothstep(.46,.81,veil)*(.27+.73*day);
 vec3 shine=mix(vec3(1.,.52,.18),vec3(1.,.92,.81),day);
 c+=shine*(.52*exp(-r*7.)+1.65*exp(-r*29.)+1.6*(1.-smoothstep(.023,.027,r)));
 for(int i=0;i<2;i++){
    vec2 q=az*vec2(3.6,6.5)+vec2(7.*float(i)+t*.017,float(i)*7.);
    float f=fbm(q)+.08*fbm(q*4.)-.55+cloudy*.23;
    f-=(y-.19)*(.41+float(i)*.62);
    float density=smoothstep(-.012,.012,f)*smoothstep(.02,.10,y);
    vec3 base=mix(vec3(.14,.15,.35),vec3(.50,.68,.91),day);
    vec3 top=mix(vec3(.3,.35,.57),vec3(1.,1.,1.),day);
    base=mix(base,vec3(.5,.28,.48),dusk);top=mix(top,vec3(1.,.71,.56),dusk);
    float edge=fbm(q+vec2(.045,.095))-fbm(q);
    vec3 cloud=mix(base,top,smoothstep(-.045,.06,-edge+y*.38-.04));
    cloud+=shine*(.18*exp(-abs(f)*39.)+.36*exp(-r*4.));
    c=mix(c,cloud,density*(.94-.44*exp(-r*6.)));
 }
 c+=shine*exp(-r*7.)*.46;
 // A narrow sun pillar and an original moving trail of stardust.
 c+=shine*exp(-abs(az.x-atan(sun.x,-sun.z))*125.-r*5.)*.23;
 vec2 b=az-vec2(-.25-.023*mod(t,24.),.38-.008*mod(t,24.));
 float trail=abs(b.y-b.x*.34);
 c+=vec3(.62,.89,1.)*exp(-trail*725.-abs(b.x)*6.)*step(0.,b.x);
 c+=vec3(.62,.88,1.)*exp(-length(b)*170.)*1.7;
 return mix(c,vec3(.42,.53,.68)*(.33+.66*day),cloudy*.71);
}

void main(){
 if(sky==1){
    vec3 d=normalize(front+(2.*uv.x-1.)*side+(2.*uv.y-1.)*up);
    gl_FragColor=vec4(heavens(d),1.); }else{
    vec2 dx=vec2(pixel.x,0.)*1.2,dy=vec2(0.,pixel.y)*1.2;
    float z=texture2D(depth,uv).r;
    float a=max(max(texture2D(depth,uv+dx).r,texture2D(depth,uv-dx).r),max(texture2D(depth,uv+dy).r,texture2D(depth,uv-dy).r));
    float line=smoothstep(.00026,.00068,a-z);
    vec3 c=texture2D(rgb,uv).rgb;
    c=mix(c,vec3(.055,.079,.16),line*.46);
    vec3 bloom=vec3(0.);
    for(int j=0;j<10;j++){
        float t=float(j)*2.4;
        vec2 off=vec2(cos(t),sin(t))*pixel.xy*(float(j)*2.6+2.);
        vec3 b=texture2D(rgb,uv+off).rgb;
        bloom+=b*smoothstep(.75,1.,dot(b,vec3(.30,.57,.13)));
    }
    c+=bloom*.024*(1.-weather.x*.67);
    c=mix(c,vec3(.065,.082,.185),.047);
    c*=1.045-.27*dot(uv-.5,uv-.5);
    gl_FragColor=vec4(c,1.);
 }
}


