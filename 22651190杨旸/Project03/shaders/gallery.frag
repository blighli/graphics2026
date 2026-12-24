#version 330 core
in vec3 P,N;
in vec2 texCoord;
flat in int kind;
uniform int objectID;
uniform vec3 eye,kd,ks;
uniform float ns,standX;
uniform bool textured,shadows;
uniform mat4 lightVP[2];
uniform vec3 lamps[2];
uniform sampler2DShadow leftDepth,rightDepth;
uniform sampler2D albedo,plaques;
out vec4 color;
const vec3 amber=vec3(1,.47,.145);
const vec3 warm=vec3(1,.825,.62);

float hash(vec2 p){
    vec3 q=fract(p.xyx*vec3(.1031,.103,.0973));
    q+=dot(q,q.yzx+33.33);
    return fract((q.x+q.y)*q.z);
}
float stoneNoise(vec2 p){
    vec2 a=floor(p), t=fract(p);
    t=t*t*(3.-2.*t);
    return mix(mix(hash(a),hash(a+vec2(1,0)),t.x),
               mix(hash(a+vec2(0,1)),hash(a+1.),t.x),t.y);
}
float sq(float x){return x*x;}
float edgeDist(vec2 p,float halfWidth){
    vec2 d=abs(p)-halfWidth;
    return length(max(d,0.))+min(0.,max(d.x,d.y));
}
// 思路与鉴赏模式相同，灯位均固定在房间坐标内。
vec3 spot(vec3 source,vec3 target,float inner,float outer,vec3 n,vec3 v,
          vec3 base,vec3 spec,float power){
    vec3 ray=source-P;
    float d=length(ray);
    vec3 l=ray/max(.001,d);
    float cone=smoothstep(outer,inner,dot(-l,normalize(target-source)));
    float shine=pow(max(0.,dot(n,normalize(l+v))),power);
    return (base+spec*shine)*max(0.,dot(n,l))*cone/(1.+.105*d*d);
}
// 线性硬件比较叠加 3×3 PCF。按法线斜率增加偏移，并限制掠射角的上限。
float visibility(int id,vec3 n) {
    if(!shadows) return 1.;
    vec4 clip=lightVP[id]*vec4(P,1.);
    if(clip.w<=0.) return 1.;
    vec3 q=clip.xyz/clip.w*.5+.5;
    if(any(lessThan(q,vec3(0))) || any(greaterThan(q,vec3(1)))) return 1.;
    float nl=clamp(dot(n,normalize(lamps[id]-P)),.1,1.);
    float slope=min(3.,sqrt(1.-nl*nl)/nl);
    vec2 pixel=1./vec2(textureSize(leftDepth,0));
    q.z-=pixel.x*(.42+1.75*slope);
    // 台面只接收高于它的投影，放宽滤波时按平面导数补偿比较深度。
    if(objectID==0 && kind==10 && n.y>.99){
        vec3 axis=normalize(vec3(P.x<0.?-standX:standX,1.22,0)-lamps[id]);
        vec3 right=normalize(cross(axis,vec3(0,0,-1)));
        vec3 up=cross(right,axis);
        vec2 dz=vec2(right.y,up.y)*(2.*tan(radians(28.))*1.55*5.45/
                   ((5.45-1.55)*(lamps[id].y-P.y)));
        float total=0.;
        for(int y=-3;y<=3;y++) for(int x=-3;x<=3;x++){
            vec2 offset=vec2(x,y)*pixel*2.8;
            vec3 coord=q+vec3(offset,dot(dz,offset));
            total+=id==0 ? texture(leftDepth,coord) : texture(rightDepth,coord);
        }
        return total/49.;
    }
    float sum=0.;
    for(int y=-1;y<=1;y++) for(int x=-1;x<=1;x++){
        vec3 coord=q+vec3(vec2(x,y)*pixel*1.15,0);
        sum+=id==0 ? texture(leftDepth,coord) : texture(rightDepth,coord);
    }
    return sum/9.;
}
vec3 encode(vec3 x){
    float peak=max(x.x,max(x.y,x.z));
    if(peak>.79) x*=(1.-.21*exp(-4.76*(peak-.79)))/peak;
    return mix(1.055*pow(max(x,vec3(0)),vec3(1./2.4))-.055,12.92*x,
               lessThanEqual(x,vec3(.0031308)));
}
void main(){
    vec3 n=normalize(N), v=normalize(eye-P);
    vec2 local=vec2(abs(P.x)-standX,P.z);
    float side=P.x<0.?-1.:1.;
    int lamp=side<0.?0:1;
    vec3 overhead=lamps[lamp];
    vec3 aim=vec3(side*standX,1.22,0);
    vec3 rgb;
    if(objectID!=0){
        vec3 base=textured ? texture(albedo,texCoord).rgb : kd;
        if(objectID==2){
            // 连续洗墙灯沿画幅延伸，边缘保持照度。
            vec3 l=normalize(vec3(clamp(P.x,-3.84,3.84),3.2,-5.65)-P);
            rgb=base*(vec3(.51)+vec3(1,.89,.72)*1.24*max(dot(l,n),0.));
        }else{
            vec3 light=spot(overhead,aim,.979,.907,n,v,base,ks,ns);
            vec3 fill=normalize(vec3(-side*2.,2.35,3.1)-P);
            vec3 rim=normalize(vec3(side*3.8,3.4,-2.5)-P);
            rgb=base*(vec3(.18,.187,.207)+.38*max(dot(fill,n),0.))
                +light*vec3(1,.935,.84)*(objectID==1 ? 4.12 : 3.62)*visibility(lamp,n)
                +base*warm*.82*max(dot(rim,n),0.);
        }
    }else if(kind==8) rgb=vec3(2.1,1.62,1.08);
    else if(kind==7) rgb=vec3(1.9,.87,.24);
    else if(kind==1){
        // 石板接缝按像素足迹抗锯齿，板内用多尺度矿物色差打破重复。
        vec2 p=texCoord/1.18+vec2(.5,.12);
        vec2 seams=abs(fract(p+.5)-.5);
        float aa=max(.0001,max(fwidth(p.x),fwidth(p.y)));
        float line=1.-smoothstep(.0,.0018+aa,min(seams.x,seams.y));
        vec2 q=mat2(.88,.47,-.47,.88)*P.xz*vec2(1.6,3.8);
        float warp=stoneNoise(q*.65);
        float fine=stoneNoise(q*21.+warp);
        float cloud=.45*warp+.33*stoneNoise(q*2.3+warp)+.22*fine;
        float vein=pow(1.-abs(2.*stoneNoise(q*1.3+cloud*1.5)-1.),12.);
        float stone=.52+.19*hash(floor(p))+.68*cloud+.18*vein;
        vec3 base=vec3(.079,.076,.074)*stone;
        float rough=clamp(.29+.24*cloud+.09*fine,.3,.65);
        rgb=base*vec3(.15,.16,.20);
        // 世界空间粗糙高光，随视线改变。两盏主灯的位置与阴影矩阵一致。
        for(int j=0;j<4;j++){
            float z=j==0?-5.05:j==1?-2.5:j==2?1.02:4.8;
            for(int i=-1;i<=1;i++){
                bool mainLamp=j==2 && i!=0;
                vec3 source=mainLamp ? lamps[i<0?0:1] : vec3(float(i)*standX,4.164,z);
                vec3 delta=source-P;
                vec3 l=normalize(delta);
                float gloss=pow(max(dot(n,normalize(l+v)),0.),mix(220.,52.,rough));
                float contribution=1.;
                if(mainLamp){
                    vec3 axis=normalize(vec3(float(i)*standX,1.22,0)-source);
                    contribution=smoothstep(.907,.979,dot(axis,-l));
                    if(contribution>0.) contribution*=visibility(i<0?0:1,n);
                }
                rgb+=warm*contribution*(base*.16+(.52-.47*rough)*gloss)
                     /(1.+.14*dot(delta.xz,delta.xz));
            }
        }
        float d=max(0.,edgeDist(local,.55));
        vec2 nearest=clamp(local,vec2(-.585),vec2(.585));
        vec3 strip=normalize(vec3(nearest.x-local.x,.53,nearest.y-local.y));
        float sheen=pow(max(dot(n,normalize(strip+v)),0.),mix(45.,13.,rough));
        rgb*=.37+.63*smoothstep(.07,.79,d);
        rgb+=amber*(.35*exp(-4.7*d)+.235*sheen*exp(-1.6*d))*(.56+.75*cloud);
        rgb*=1.-.27*line;
        rgb*=.56+.44*smoothstep(0.,.52,min(6.-abs(P.x),6.72-abs(P.z)));
    }else if(kind==2){
        vec2 uv=texCoord;
        float grain=stoneNoise(uv*107.)*.10+stoneNoise(uv*6.)*.06;
        
        float y=P.y;
        float h=abs(n.x)>.5 ? P.z : P.x;
        float pools=exp(-.44*sq(abs(h)-3.5))+.55*exp(-.4*h*h);
        rgb=vec3(.009,.012,.021)*(.53+.47*pools)*(.66+grain)
            *(.55+.45*smoothstep(0.,.85,y))*(1.-.63*smoothstep(3.3,4.5,y));
        rgb*=.60+.4*smoothstep(0.,1.,6.-abs(h));
        rgb+=warm*.006*pools*exp(-sq(y-2.3)*.57);
        if(P.z<-6.5) rgb+=amber*.011*(1.-smoothstep(3.9,4.4,abs(P.x)))*exp(-4.*abs(abs(y-2.)-1.09));
    }else if(kind==5){
        rgb=vec3(.004)+amber*(.004+.68*exp(-17.*abs(.53-P.y))+.032*exp(-17.*P.y))*(.84+.26*stoneNoise(texCoord*85.));
    }else if(kind==9){
        rgb=vec3(.024,.016,.010)+warm*.23*exp(-2.8*abs(3.-P.y));
    }else if(kind==10 || kind==11 || kind==4){
        vec3 base=kind==11 ? vec3(.28,.165,.068) : vec3(.024,.023,.022);
        base*=.76+.21*stoneNoise(texCoord*96.)+.19*stoneNoise(texCoord*17.);
        float lit=visibility(lamp,n);
        rgb=base*(.39+.12*n.z)+3.65*lit*warm*spot(overhead,aim,.983,.89,n,v,base,vec3(.06),26.);
        if(kind==10) rgb+=(lit*warm*.092+vec3(.027,.023,.019))*exp(-2.45*dot(local,local));
        if(kind==10 && n.y>.9){
            // 器物底边附近的接触遮蔽
            float radius=side<0.?.38:.30;
            float d=length(local*vec2(1.,side<0.?1.18:1.));
            rgb*=.76+.24*smoothstep(radius-.09,radius+.14,d);
        }
    }else if(kind==6) rgb=vec3(.16,.09,.035)*(.65+.35*n.z);
    else if(kind==12) rgb=vec3(.013,.011,.010)*(.26+.76*abs(n.x)+.28*abs(n.y));
    else rgb=vec3(.006,.006,.007)*(.78+.35*n.y+.13*n.x);
    // 金属板正面直接采样刻字遮罩，使用原几何的局部 UV，不叠加共面多边形。
    if(objectID==0 && ((kind==11 && n.y>.90) || (kind==13 && n.z>.99))){
        bool wall=kind==13;
        vec2 uv=wall ? texCoord*vec2(1./.55,-1./.309375)+.5
                     : texCoord.yx/vec2(.29,.164)+.5;
        float row=wall ? 1. : (P.x<0. ? 0. : 2.);
        if(wall) rgb=vec3(.39,.237,.098)*(.87+.20*stoneNoise(texCoord*95.));
        float mask=texture(plaques,vec2(uv.x,(uv.y+row)/3.)).r;
        rgb=mix(rgb,vec3(.009,.005,.003),mask);
    }
    color=vec4(encode(rgb),1);
}
