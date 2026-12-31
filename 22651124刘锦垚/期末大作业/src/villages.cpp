#include "scene.hpp"

namespace land {
namespace {
void window(Mesh& m,Vec3 c,float w,float h,float s,Ink trim,Ink pane=glass) {
    m.block(c,{w+.21f,h+.22f,.123f},trim);
    m.block(c+Z*(s*.073f),{w,h,.064f},pane);
    m.block(c+Z*(s*.12f),{.062f,h,.044f},trim);
    m.block(c+Z*(s*.122f)+Y*(.18f*h),{w,.055f,.04f},trim);
    m.block(c-Y*(h*.5f+.114f),{w+.36f,.108f,.42f},cream);
}

void roof(Mesh& m,Vec3 p,float w,float d,float rise,Ink color,bool trim) {
    for (float s:{-1.f,1.f}) {
        Vec3 e=p+Z*(s*d*.5f),r=p+Y*rise;
        m.beam(e,r,w,.213f,color);
        m.block(e,{w,.22f,.251f},trim?trunk:color);
        if(trim) {
            m.block(e-Y*.105f,{w,.082f,.269f},cream);
            for(float side:{-1.f,1.f}) m.beam(e+X*(side*w*.5f),r+X*(side*w*.5f),.166f,.234f,cream);
            for(float x=-w*.5f+.36f;x<w*.5f;x+=.69f)
                m.beam(e+X*x+Y*.11f,r+X*x+Y*.11f,.066f,.069f,tint(color,.87f));
        }
    }
    m.rod(p+Y*rise-X*w*.505f,p+Y*rise+X*w*.505f,.173f,tint(color,.85f),8);
}

void house(Mesh& m,Vec3 base,float w,float d,float h,Ink color,Ink top,bool near) {
    float ridge=d*.36f;
    m.block(base+Y*(h*.5f-1),{w,h+2,d},color);
    for(float s:{-1.f,1.f}) {
        Vec3 p=base+X*(w*s*.5f)+Y*h;
        m.tri(p-Z*d*.5f,p+Z*d*.5f,p+Y*ridge,color);
        m.block(p+Y*.61f+X*s*.016f,{.14f,.726f,.597f},glass);
    }
    roof(m,base+Y*h,w+.93f,d+.99f,ridge+.31f,top,near);
    Vec3 chimney=base+Vec3{w*.247f,h+ridge,.135f*d};
    m.block(chimney,{.714f,2.37f,.717f},0x995034|stone);
    m.block(chimney+Y*1.16f,{.886f,.22f,.891f},cream);
    for(float s:{-1.f,1.f}) {
        Vec3 c=base+Z*(s*d*.5f);
        if(near) {
            m.block(c+Y*.213f,{w+.19f,.442f,.276f},0x917c62|stone);
            m.block(c+Y*1.21f,{1.18f,2.46f,.147f},trunk);
            m.block(c+Y*1.524f+Z*(s*.085f),{.78f,1.07f,.113f},glass);
            for(float q:{-1.f,1.f}) m.block(c+X*(q*(w*.5f-.062f))+Y*h*.5f,{.188f,h,.21f},trunk);
        }
        for(float q:{-1.f,1.f}) {
            Vec3 pos=c+X*(q*w*.31f)+Y*1.624f;
            if(near) window(m,pos,1.184f,1.47f,s,trunk);
            else m.block(pos,{1.16f,1.508f,.095f},glass);
        }
        if(h>5.22f) {
            m.block(c+Y*3.15f,{w+.24f,.19f,.31f},trunk);
            for(int j=-1;j<=1;++j) m.block(c+X*(j*w*.31f)+Y*4.34f,{1.08f,1.36f,.113f},glass);
        }
    }
}

void lampPost(Mesh& m,Vec3 p) {
    m.rod(p,p+Y*3.7f,.061f,dark,8);
    m.cone(p,p+.61f*Y,.19f,.094f,dark,8);
    m.cone(p+Y*3.53f,p+Y*4.114f,.185f,.257f,0xffd176|lamp,6);
    m.cone(p+Y*4.096f,p+Y*4.356f,.38f,.064f,dark,6);
}
void parcel(Mesh& m,Vec3 p,Ink color) {
    m.block(p,{.882f,.663f,.623f},color);
    m.block(p,{.083f,.69f,.653f},cream);
    m.block(p,{.912f,.69f,.079f},cream);
}

void station(Mesh& m,int i) {
    auto a=stations[i];
    float s=a.side;
    Ink top=i==0?0xa9442c:i==1?0x22677b:0x9e3526;
    Ink accent=i==0?0x146256:i==1?0x1c5578:0x8c3927;
    Vec3 p{a.x,0,a.z};
    m.block(p+Z*(s*6.105f)+Y*.263f,{42,1.31f,8.1f},0xb39c7d|stone);
    m.block(p+Z*(s*6.105f)+Y*.834f,{42.28f,.189f,8.2f},0xf3d6a3|stone);
    for(int j=-20;j<=20;j++) {
        m.block(p+Z*(s*2.135f)+Y*.821f+X*float(j),{.942f,.211f,.29f},j%2==0?cream:0xda952c);
    }
    Vec3 center=p+Z*(s*9.81f)+Y*.926f;
    house(m,center,16.5f,6.3f,4.81f,0xffdfad,top,true);
    // 站钟、钟楼、挑檐和双语站牌。
    Vec3 tower=center+X*4.86f;
    m.block(tower+Y*4.05f,{3.78f,8.11f,3.89f},0xffedc8);
    for(int j=0;j<4;j++) {
        m.local=translate(tower)*yawMatrix(j*.5f*pi);
        m.block({0,7.939f,1.934f},{3.917f,.316f,.258f},accent);
        m.tri({-2.237f,8.144f,2.249f},{2.237f,8.144f,2.249f},{0,10.615f,0},top);
        m.block({0,8.126f,2.11f},{4.501f,.206f,.285f},top);
        m.rod({0,6.74f,1.965f},{0,6.74f,2.065f},.966f,dark,24);
        m.rod({0,6.74f,2.055f},{0,6.74f,2.088f},.836f,glow|0xffebae,28);
        for(int k=0;k<12;k++) {
            float t=k*pi/6;
            m.block({.722f*std::sin(t),6.74f+.722f*std::cos(t),2.107f},{.073f,.077f,.053f},dark);
        }
        m.beam({0,6.74f,2.143f},{.33f,7.15f,2.143f},.086f,.086f,dark);
        m.beam({0,6.74f,2.146f},{-.58f,6.60f,2.146f},.059f,.059f,red);
    }
    m.local={};
    m.rod(tower+Y*10.4f,tower+Y*11.35f,.039f,brass);
    m.block(tower+Y*11.131f+X*.42f,{.852f,.4f,.043f},red);
    for(int k=-2;k<=2;k++) {
        Vec3 q=p+X*(k*4.03f)+Z*(s*5.435f);
        m.block(q+Y*2.88f,{.22f,4.02f,.22f},accent);
        m.block(q+Y*1.21f,{.369f,.66f,.369f},cream);
        for(float f:{-1.f,1.f}) m.beam(q+Y*3.55f,q+Y*4.628f+X*(f*1.143f),.165f,.147f,accent);
    }
    m.block(p+Y*4.774f+Z*(5.2f*s),{18.02f,.23f,4.257f},accent);
    m.block(p+Y*4.896f+Z*(5.2f*s),{18.16f,.102f,4.378f},top);
    for(int j=0;j<19;j++) m.block(p+X*((j-9)*.95f)+Y*4.62f+Z*(3.057f*s),
        {.96f,.435f,.161f},j%2?ivory:top);
    for(float offset:{-5.f,5.f}) {
        Vec3 q=p+X*offset+Y*3.795f+Z*(s*3.27f);
        m.block(q,{4.61f,1.09f,.174f},accent);
        m.sign(q-Z*s*.094f,X*(-s*2.24f),Y*.517f,i);
    }
    for(float dx:{-18.14f,18.14f}) {
        lampPost(m,p+X*dx+Z*s*3.08f+Y*.93f);
        Vec3 v=p+X*dx+Y*2.773f+Z*s*4.41f;
        m.block(v,{4.12f,1.142f,.194f},accent);
        m.sign(v-Z*.103f*s,X*(-s*2.f),Y*.53f,i);
        for(float u:{-1.f,1.f}) m.block(v+X*(u*1.61f)-Y*1.045f,{.144f,2.24f,.143f},accent);
    }
    Vec3 box=a.box();
    m.block(box-Y*.55f,{.88f,1.522f,.664f},0xb72c22);
    m.rod(box-X*.442f,box+X*.442f,.333f,0xe84e26,14);
    for(float side:{-1.f,1.f}) {
        m.block(box-Y*.198f-Z*(side*.346f),{.62f,.135f,.041f},dark);
        m.block(box-Y*.077f-Z*(side*.375f),{.72f,.042f,.129f},gold);
        m.block(box-Y*.652f-Z*(side*.35f),{.566f,.383f,.045f},cream);
        Vec3 seal=box-Y*.635f-Z*(side*.383f);
        for(float q:{-1.f,1.f}) m.beam(seal+Vec3{q*.255f,.144f,0},seal-Y*.057f,.02f,.031f,red,Z);
        m.rod(seal-Y*.058f,seal-Y*.058f-Z*side*.021f,.055f,red,10);
    }
    for(int j=0;j<3;j++) {
        float x=i==0?-1.f:1.f;
        parcel(m,box+X*(x*(1.6f+(j%2)*.98f))+Y*(-1.09f+.68f*(j/2))+.487f*s*Z,j%2?0xc18547:0xeaaf62);
    }
    for(int k=-1;k<=1;k+=2) {
        Vec3 bench=p+X*(k*6.936f)+Z*(4.569f*s)+Y*1.454f;
        m.block(bench,{2.291f,.127f,.579f},timber);
        m.block(bench+Z*s*.273f+Y*.319f,{2.286f,.482f,.09f},trunk);
        for(float q:{-1.f,1.f}) m.block(bench+X*q*.847f-Y*.309f,{.155f,.577f,.436f},dark);
    }
}

void lighthouse(Mesh& m) {
    Vec3 o{28,-.17f,-19.53f};
    m.oval(o-Y*4.25f,{7.72f,5.04f,7.385f},0x9d9381|stone,11,5);
    for(int i=0;i<5;i++) {
        float r=2.415f-i*.211f;
        m.cone(o+Y*(i*2.277f),o+Y*((i+1)*2.277f),r,r-.211f,i%2?0xc13e2b:ivory,18);
    }
    m.rod(o+Y*11.32f,o+Y*11.73f,2.04f,iron,20);
    m.rod(o+Y*11.74f,o+Y*13.48f,1.27f,0xffc45f|lamp,14);
    for(int i=0;i<10;i++) {
        Vec3 a=o+Vec3{std::cos(i*pi*.2f),0,std::sin(i*pi*.2f)}*1.29f;
        m.rod(a+Y*11.5f,a+Y*13.56f,.065f,dark,6);
    }
    m.cone(o+Y*13.496f,o+Y*14.912f,1.91f,.15f,red,18);
    m.rod(o+Y*14.85f,o+Y*16.218f,.073f,brass,8);
    for(float z:{-1.f,1.f}) {
        m.block(o+Z*(z*2.306f)+Y*1.581f,{1.137f,2.591f,.22f},trunk);
        m.block(o+Z*(z*1.904f)+Y*5.754f,{.72f,1.25f,.259f},glass);
    }
    for(int i=0;i<29;i++) {
        float x=-30.f+i*.5f;
        m.block({x,-.13f,-10},{.48f,.3f,3.256f},timber);
        if(i%4==0) for(float s:{-1.f,1.f}) m.rod({x,-10,-10+s*1.335f},{x,.6f,-10+s*1.335f},.169f,trunk,8);
    }
    m.block({-30,-.136f,-16.8f},{3.66f,.341f,14.9f},timber);
    for(int j=0;j<4;j++) m.rod({-29,-10,-13.f-j*2.71f},{-29,.446f,-13.f-j*2.71f},.21f,trunk,8);
}

void windmill(Mesh& m) {
    Vec3 foot{-30,-.48f,-71};
    m.cone(foot,foot+Y*10.15f,3.13f,1.98f,0xffe8b7|stone,12);
    m.cone(foot+Y*10.05f,foot+Y*13.22f,2.58f,.203f,red,12);
    m.block(foot+Y*2.24f+Z*2.9f,{1.39f,2.91f,.261f},trunk);
    m.block(foot+Y*5.44f+Z*2.53f,{.892f,1.209f,.184f},glass);
    m.rod(foot+Y*9.28f+Z*1.738f,foot+Y*9.28f+Z*2.911f,.323f,dark,14);
}
} // namespace

void towns(Mesh& m,const Rail&) {
    for(int i=0;i<3;++i) station(m,i);
    lighthouse(m);windmill(m);
    RNG rand{614};
    constexpr Ink walls[]={0xffebbb,0xeab278,0xffd190,0xf8eee0,0xc68450};
    constexpr Ink roofs[]={0x9c3f28,0x3b6267,0xc75a30,0x74402c,0x456552};
    for(int i=0;i<285;i++) {
        float x=rand.range(-172,170),z=rand.range(-106,89);
        float h=height(x,z);
        if(h<-.3f || Rail::clearance(x,z)<16 || (z>25&&z<88&&std::abs(x)<88)) continue;
        if ((std::abs(x)<49 && z<-20 && z>-87) || rand.next()<.74f) continue;
        m.local=translate({x,h-.51f,z})*yawMatrix(rand.range(-.87f,.87f));
        house(m,{},rand.range(5.4f,9),rand.range(5,6.34f),rand.range(3.4f,6.43f),walls[rand.index(5)],roofs[rand.index(5)],false);
    }
    m.local={};
    for(int i=0;i<6;i++) {
        float x=11.f*i-24;
        house(m,{x,height(x,-84)-.342f,-84},8,6,i%2?4.1f:6.25f,walls[i%5],roofs[i%5],true);
    }
    for(int j=0;j<3;++j) {
        float x=48+15.f*j;
        house(m,{x,height(x,23)-.399f,23},9,6.854f,j?6.11f:4.12f,
              walls[(j+1)%5],roofs[(j+2)%5],true);
    }
}
} // namespace land
