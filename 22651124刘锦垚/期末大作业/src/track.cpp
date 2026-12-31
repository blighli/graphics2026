#include "scene.hpp"

namespace land {
namespace {
void viaduct(Mesh& m) {
    // 十孔石拱桥。每块拱石用两条相邻的椭圆半径和两侧墙面围合。
    constexpr float z=44,span=11.2f,start=-70.f;
    constexpr Ink sandstone=0xcc9366|stone, pale=0xffdb9c|stone,wall=0xce9a70|stone;
    m.block({-14,-.28f,z},{112,.55f,4.44f},wall);
    for(int i=0;i<=10;i++) {
        float x=start+i*span;
        m.block({x,-5.59f,z},{1.26f,10.16f,4.2f},sandstone);
        m.block({x,-5.98f,z},{1.93f,1.82f,4.94f},0x836958|stone);
        m.block({x,-4.99f,z},{1.83f,.39f,4.56f},pale);
        m.block({x,-2.51f,z},{.91f,4.76f,4.59f},0xd4a476|stone);
        if(i==10) break;
        float cx=x+span*.5f;
        auto arc=[&](int j,float r,float h) {
            float a=j*pi/17;
            return Vec3{cx+r*std::cos(a),-4.94f+h*std::sin(a),z};
        };
        for(int j=0;j<17;j++) {
            Vec3 a=arc(j,4.39f,3.72f),b=arc(j+1,4.39f,3.72f),c=arc(j+1,5.03f,4.26f),d=arc(j,5.03f,4.26f);
            for(float side:{-1.f,1.f}) {
                Vec3 q=Z*(2.25f*side),e=Z*(2.105f*side);
                m.quad(a+q,b+q,c+q,d+q,j%2==0?pale:0xf1c18c|stone);
                m.quad(c+e,d+e,Vec3{d.x,-.52f,z}+e,Vec3{c.x,-.52f,z}+e,wall);
                m.quad(c+e,d+e,d+q,c+q,sandstone);
            }
            m.quad(a-Z*2.25f,b-Z*2.25f,b+Z*2.25f,a+Z*2.25f,0x9d6544|stone);
        }
    }
    for(float s:{-1.f,1.f}) {
        float y=.056f,zz=z+2.2f*s;
        m.block({-14,-.26f,zz},{112.2f,.22f,.36f},pale);
        m.block({-14,-.056f,zz},{112.2f,.18f,.37f},dark);
        m.block({-14,y+.67f,zz},{112.1f,.071f,.085f},0xbc402c);
        m.block({-14,y+.27f,zz},{112,.045f,.045f},iron);
        for (int j=0;j<=80;j++) {
            float x=start+j*1.4f;
            m.block({x,.378f,zz},{.076f,.78f,.076f},0x963324);
            if(j%8==0) m.block({x,.38f,zz},{.242f,.83f,.242f},red);
        }
    }
}

void stretch(Mesh& m,const Rail& rail,float s0,float s1,int branch) {
    int n=int(std::ceil((s1-s0)/.77f));
    for (int i=0;i<n;++i) {
        float s=mix(s0,s1,(i+.5f)/n);
        RailPose p=rail.at(s,branch);
        Vec3 a=rail.at(mix(s0,s1,float(i)/n),branch).pos;
        Vec3 b=rail.at(mix(s0,s1,float(i+1)/n),branch).pos;
        Vec3 u=unit(b-a),z=cross(u,Y);
        float len=length(b-a)+.023f;
        bool extra=branch==1 && (s-s0<9.4f || s1-s<9.4f);
        if (!extra) {
            m.block(p.pos-Y*.101f,{len,.224f,3.36f},0x746961|stone,u,Y,z);
            for(float sign:{-1.f,1.f}) {
                m.quad(a+z*(sign*1.66f),b+z*(sign*1.66f),b+z*(sign*2.22f)-.36f*Y,a+z*(sign*2.22f)-.36f*Y,0x948474|stone);
            }
            m.block(p.pos+Y*.088f,{.267f,.18f,2.82f},i%3?0x65402e|wood:0x845037|wood,u,Y,z);
        }
        for(float side:{-1.f,1.f}) {
            // 在岔尖处让出活动尖轨的位置。
            if(branch==1 && (s-s0<1.1f || s1-s<1.1f)) continue;
            Vec3 root=p.pos+z*(side*.82f);
            m.block(root+Y*.256f,{len,.177f,.084f},iron,u,Y,z);
            m.block(root+Y*.364f,{len,.072f,.149f},0xafb2a7|metal,u,Y,z);
            if(i%2==0) m.block(root+Y*.192f,{.204f,.039f,.35f},steel,u,Y,z);
        }
    }
}
void signal(Mesh& m,Vec3 p) {
    m.block(p+Y*.21f,{.66f,.42f,.66f},0x686653|stone);
    m.rod(p,p+Y*4.82f,.094f,iron,9);
    for(int k=0;k<3;k++) m.rod(p+Y*(.6f+k*.69f),p+Y*(.9f+k*.69f),.098f,cream,9);
    m.block(p+Y*4.14f,{.36f,1.78f,.832f},dark);
    m.block(p+Y*4.14f-X*.199f,{.11f,1.65f,.75f},0x17252d);
    for (int j=0;j<2;j++) {
        Vec3 a=p+Y*(3.79f+j*.68f);
        m.rod(a-X*.21f,a-X*.31f,.284f,iron,15);
        m.block(a+Y*.301f-X*.35f,{.382f,.061f,.563f},dark);
    }
}
}
void track(Mesh& m,const Rail& rail) {
    viaduct(m);
    stretch(m,rail,0,rail.fork,0);
    stretch(m,rail,rail.fork,rail.length(),0);
    stretch(m,rail,rail.fork,rail.length(),1);
    // 指示灯、转辙机和两块分支站名牌。
    for(int k=0;k<2;k++) {
        auto p=rail.at(rail.fork+16,k);
        Vec3 base=p.pos+Z*(k==0?3.12f:-3.12f);
        signal(m,base);
        m.block(base+Y*2.72f,{.156f,1.05f,3.91f},dark);
        m.sign(base+Y*2.72f-X*.081f,Z*1.89f,Y*.478f,k+1);
    }
    m.block({-73,.27f,-41.49f},{1.38f,.54f,.621f},0x343d41);
    for(int j=0;j<10;j++) {
        Vec3 p{-78+.8f*j,.146f,-41.49f};
        m.block(p,{.15f,.22f,.35f},0xe5ad32);
    }

    Vec3 prior{};
    int n=int(rail.fork/19);
    for(int i=0;i<=n;i++) {
        float s=i*rail.fork/n;
        auto a=rail.at(s,0);
        Vec3 p=a.pos+a.left()*5.8f;
        if ((s>rail.south-7 && s<rail.south+189) || (s>rail.fork-58 && s<rail.fork)) {prior={};continue;}
        p.y=height(p.x,p.z);
        Vec3 tip=p+Y*6.32f;
        m.rod(p-Y*.32f,tip,.106f,trunk,7);
        m.block(tip-Y*.41f,{.161f,.192f,2.223f},trunk,a.forward,Y,cross(a.forward,Y));
        for(float side:{-1.f,1.f}) m.rod(tip-.4f*Y+side*.834f*a.left(),tip-.13f*Y+side*.834f*a.left(),.09f,ivory,7);
        if(prior.y>1) {
            Vec3 b=prior;
            for(int k=1;k<=8;k++) {
                float t=k/8.f;
                Vec3 c=mix(prior,tip,t)-Y*(2.22f*t*(1-t));
                m.beam(b,c,.036f,.036f,dark);
                b=c;
            }
        }
        prior=tip;
    }
    for(auto p:stations) {
        // 停靠区的标线与程序判定使用相同的四米容差。
        m.block({p.x,.939f,p.z+p.side*2.265f},{2*Dispatch::tolerance,.018f,.227f},0xffc643);
        m.block({p.x,.952f,p.z+p.side*2.371f},{.252f,.022f,.75f},0xfff9d7);
        float opposite=p.z-2.92f*p.side;
        m.rod({p.x,0,opposite},{p.x,3.17f,opposite},.064f,dark,8);
        m.block({p.x,2.82f,opposite},{.16f,1.27f,1.23f},red);
        for (float d:{1.f,-1.f}) m.sign({p.x+d*.082f,2.82f,opposite},Z*(-d*.57f),Y*.57f,5);
        for(int i=0;i<=6;i++) {
            float x=p.x-3.48f+1.16f*i;
            m.block({x,.96f,p.z+p.side*2.623f},{.6f,.021f,.152f},cream);
        }
    }
}
} // namespace land
