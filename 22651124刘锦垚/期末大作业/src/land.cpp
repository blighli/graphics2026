#include "scene.hpp"
#include <cmath>

namespace land {
namespace {
float wave(float x,float z) {
    return .45f*std::sin(.094f*x+.083f*z)+.29f*std::cos(.149f*z-.16f*x)+
           .17f*std::sin(.307f*x-.171f*z)+.09f*std::cos(.551f*x+.334f*z);
}
float distanceToTown(float x,float z) {
    float d=1000;
    for(auto& a:stations)
        d=std::min(d,std::hypot(std::max(0.f,std::abs(x-a.x)-23.f),std::max(0.f,std::abs(z-a.z-6*a.side)-8.5f)));
    return d;
}
void pine(Mesh& m,Vec3 p,float h,Ink col) {
    m.rod(p-Y*.38f,p+Y*(.61f*h),.048f*h,trunk,5);
    for (int i=0;i<3;i++) {
        float start=.19f+.19f*i;
        m.cone(p+Y*(start*h),p+Y*(h*(.66f+.17f*i)),h*(.25f-.038f*i),0,tint(col,.81f+.12f*i),7);
    }
}
void maple(Mesh& m,Vec3 p,float h,Ink col,RNG& rand) {
    m.cone(p-Y*.3f,p+Y*(.81f*h),.057f*h,.021f*h,trunk,6);
    for (int k=-1;k<=1;++k) {
        Vec3 q=p+Vec3{.148f*k,.77f-.18f*std::abs(k),rand.range(-.158f,.158f)}*h;
        float r=(k==0?.303f:.201f)*h;
        if(k) m.rod(p+.34f*h*Y,q,h*.032f,trunk,5);
        m.oval(q,{r,1.1f*r,r*.98f},tint(col,k==0 ? 1.08f : .91f),7,4,rand.next());
    }
}
void mountains(Mesh& m,RNG& rand) {
    // 两圈峰峦，以方位角复用相邻边，雪线沿不同棱脊稍有起伏。
    for (int layer=0;layer<2;layer++) {
        int count=layer==0?32:27;
        for (int i=0;i<count;i++) {
            float a=2*pi*(i+rand.range(-.35f,.35f))/count;
            float r=layer==0?1.f:1.29f;
            Vec3 center{r*267*std::cos(a),-7,r*196*std::sin(a)};
            float h=layer==0?rand.range(40,76):rand.range(85,149);
            float radius=rand.range(57,91);
            Ink col=layer==0 ? 0x557c73 : 0x67849b;
            Vec3 top=center+Vec3{rand.range(-18,18),h,rand.range(-21,21)};
            Vec3 rings[4][11];
            for(int k=0;k<11;k++) {
                float b=2*pi*k/11,dr=radius*rand.range(.8f,1.19f);
                Vec3 ray{std::sin(b),0,std::cos(b)};
                rings[0][k]=center+ray*dr;
                rings[1][k]=mix(center,top,.345f)+ray*dr*rand.range(.55f,.87f)+Y*rand.range(-8,8);
                float t=rand.range(.58f,.805f);
                rings[2][k]=mix(center,top,t)+ray*dr*(1-t)*rand.range(.7f,1.42f);
                rings[3][k]=top;
            }
            for(int j=0;j<3;j++) for(int k=0;k<11;k++) {
                int l=(k+1)%11;
                Ink tone=j==2 && layer ? 0xfff6db : tint(col,rand.range(.83f,1.13f));
                m.tri(rings[j][k],rings[j][l],rings[j+1][l],tone);
                if(j!=2) m.tri(rings[j][k],rings[j+1][l],rings[j+1][k],tone);
            }
        }
    }
}
} // namespace

float shore(float x,float z) {
    float d=(std::hypot((x+12)/76.f,(z-11)/61.f)-1)*61+3.3f*wave(x,z);
    d=std::max(d,-z-19.f+1.2f*std::sin(x*.27f));
    if(z>17) d=mix(d,std::abs(x+14.f)-54.f,smooth(17,41,z)*(1-smooth(48,74,z)));
    return d;
}

float height(float x,float z) {
    float bank=shore(x,z),d=Rail::clearance(x,z);
    float plain=std::min(d-4.2f,distanceToTown(x,z));
    float hills=smooth(2,24,plain)*(1.0f+wave(x,z)*2.1f+smooth(12,60,plain)*9.f);
    hills+=smooth(16,65,d)*std::max(0.f,wave(.52f*x, .51f*z)+.26f)*20;
    return -.06f+hills*smooth(-2.5f,6.5f,bank)-11.f*(1-smooth(-5.7f,2.9f,bank));
}

void build(Mesh& m,const Rail& rail) {
    (void)rail;
    RNG rand{22651124};
    mountains(m,rand);
    // 地形网格在站台和路基周围平整，湖岸沿等高线渐变。
    constexpr float step=2.f;
    for (int z=-170;z<170;z+=2) for (int x=-230;x<230;x+=2) {
        auto vertex=[](float a,float b){return Vec3{a,height(a,b),b};};
        Vec3 a=vertex(x,z),b=vertex(x+step,z),c=vertex(x+step,z+step),d=vertex(x,z+step);
        float h=(a.y+b.y+c.y+d.y)/4, f=wave(.53f*x,.53f*z);
        Ink grass=f<-.24f ? 0x79a75b : f>.3f ? 0x9eba58 : 0x89ae59;
        if(z<-45) grass=f>.28f ? 0xcca650 : 0xa6ad50;
        if (h>9) grass=0x567e57;
        if (h<-1.25f) grass=h<-4.4f ? 0xe0be80 : 0x94a34b;
        Ink col=tint(grass|turf,rand.range(.97f,1.03f));
        if (rand.next()>.5f) {m.tri(a,d,c,col);m.tri(a,c,b,col);}
        else {m.tri(a,d,b,col);m.tri(d,c,b,col);}
    }

    constexpr Ink firs[]={0x17655a,0x215e4b,0x307b55,0x4c8b52,0x327666};
    constexpr Ink leaves[]={0xf7b12c,0xd95524,0xe67327,0xb03e22,0xf09328,0xb3b633};
    for (int i=0;i<2850;i++) {
        float x=rand.range(-205,205),z=rand.range(-141,141),h=height(x,z);
        float clear=Rail::clearance(x,z),settlement=distanceToTown(x,z);
        if(h<-.4f || clear<8 || settlement<7 || (std::abs(x)<82 && z>28 && z<94)) continue;
        if (std::abs(x)<122 && z>-61 && z<48 && rand.next()<.61f) continue;
        float scale=rand.range(3.6f,9.8f)*(.83f+.36f*smooth(12,53,clear));
        if(clear<14) scale*=.63f;
        if((z<-48 && rand.next()<.46f) || rand.next()<.079f)
            maple(m,{x,h-.4f,z},scale*.8f,leaves[rand.index(6)]|foliage,rand);
        else pine(m,{x,h-.55f,z},scale,firs[rand.index(5)]|foliage);
    }
    for(int j=0;j<590;j++) {
        float x=rand.range(-164,164),z=rand.range(-96,98),h=height(x,z);
        if(h<sea-1.5f || Rail::clearance(x,z)<5 || distanceToTown(x,z)<4) continue;
        if (h>-.6f && rand.next()<.62f) continue;
        float r=rand.range(.55f,2.6f);
        m.oval({x,h-.27f,z},{r,r*.83f,r*1.17f},tint(0x86938b|stone,rand.range(.78f,1.17f)),6,3,rand.next());
    }
    // 铁路两侧成簇的花和短草。
    for(int i=0;i<1070;i++) {
        RailPose p=rail.at(rand.next()*rail.length(),rand.index(2));
        Vec3 o=p.pos+p.left()*((rand.index(2)?1.f:-1.f)*rand.range(2.65f,7.8f));
        o.y=height(o.x,o.z);
        if (o.y<-.5f || distanceToTown(o.x,o.z)<1.5f) continue;
        Ink flower=rand.index(2) ? 0xffdd60 : 0xfff4d8;
        for(int k=0;k<6;k++) {
            Vec3 root=o+Vec3{rand.range(-.58f,.58f),-.04f,rand.range(-.58f,.58f)};
            float h=rand.range(.24f,.66f);
            Vec3 tip=root+Vec3{.078f,h,.012f};
            m.tri(root-X*.046f,root+X*.046f,tip,0x588645|foliage);
            m.tri(root-Z*.046f,tip,root+Z*.046f,0x689443|foliage);
            if(k<2) m.oval(tip,{.069f,.068f,.064f},flower,4,2);
        }
    }
    for (int i=0;i<42;i++) {
        float a=i*2*pi/42.f,x=210.f*std::cos(a),z=180.f*std::sin(a),h=rand.range(38,91);
        for(int j=0;j<5;j++) {
            float r=rand.range(4.2f,12.5f);
            m.oval({x+rand.range(-15,15),h+rand.range(-2,2),z+rand.range(-7,7)},
                   {1.44f*r,r*.52f,r*.91f},0xfff7ed|clouds,10,5);
        }
    }
    // 两端留空，避免树冠遮住进站镜头。
    for (auto a:stations) for (int j=-3;j<=3;j++) {
        float x=a.x+7.f*j, z=a.z+a.side*17.5f;
        if(a.z==-29) continue;
        if (a.z<0 || j%2) maple(m,{x,height(x,z),z},rand.range(4.8f,7.9f),leaves[rand.index(5)]|foliage,rand);
        else pine(m,{x,height(x,z),z},rand.range(6,9),firs[rand.index(5)]|foliage);
    }
}
} // namespace land
