#include "scene.hpp"

namespace stock {
namespace {
constexpr Ink burgundy=0xa32726|enamel, vermilion=0xcf3828|enamel;
void package(Mesh& m,Vec3 p,float w) {
    m.block(p,{w,.581f,.599f},0xeaac5f|wood);
    m.block(p,{.097f,.601f,.62f},cream);
    m.block(p,{w+.012f,.604f,.089f},cream);
}
void envelope(Mesh& m,Vec3 p,float size,float side) {
    m.block(p,{1.32f*size,.83f*size,.039f},ivory);
    p+=Z*(side*.026f);
    for(float s:{-1.f,1.f}) {
        m.beam(p+Vec3{.638f*s,.371f,0}*size,p-Y*.131f*size,.021f,.049f*size,red,Z);
        m.beam(p+Vec3{.63f*s,-.38f,0}*size,p+Vec3{.22f*s,.018f,0}*size,.021f,.035f*size,red,Z);
    }
    m.rod(p-Y*.126f*size,p-Y*.126f*size+Z*(.037f*side),.139f*size,red,18);
}
void sailboat(Mesh& m) {
    m.block({0,.31f,0},{5.4f,.683f,1.81f},0xd87233);
    m.block({0,.667f,0},{5.52f,.167f,1.862f},cream);
    m.rod({-.512f,.57f,0},{-.512f,7.81f,0},.068f,trunk,7);
    m.tri({-.4f,7.65f,0},{-.4f,1.24f,0},{2.51f,1.24f,0},ivory);
    m.tri({-.6f,6.74f,0},{-.6f,1.27f,0},{-2.588f,1.27f,0},0xf4b63a);
    m.tri({-.49f,7.778f,0},{-.49f,7.28f,0},{.641f,7.78f,0},red);
}
void balloon(Mesh& m,Ink a,Ink b) {
    const float radius[]={.77f,1.32f,2.837f,3.456f,3.36f,2.81f,1.57f,.44f};
    const float y[]={0,.858f,2.69f,4.476f,5.686f,6.782f,7.70f,7.99f};
    for(int j=0;j<16;j++) {
        auto p=[&](int k,int t) {
            float angle=t*pi/8;
            return Vec3{radius[k]*std::cos(angle),y[k],radius[k]*std::sin(angle)};
        };
        for(int i=0;i<7;i++)
            m.quad(p(i,j),p(i+1,j),p(i+1,j+1),p(i,j+1),i==3?ivory:j%2?a:b);
        if(j%4==0) m.beam(p(0,j),p(0,j)-Y*1.44f,.05f,.053f,trunk);
    }
    m.block({0,-1.705f,0},{1.63f,.777f,1.413f},timber);
    m.block({0,-1.38f,0},{1.761f,.151f,1.522f},trunk);
    m.rod(-Y*.26f,Y*.214f,.199f,glow|0xff9727,8);
}
} // namespace
void wheel(Mesh& m) {
    m.rod(Z*-.963f,Z*.963f,.134f,iron,14);
    for(float s:{-1.f,1.f}) {
        Vec3 o=Z*(s*.824f);
        m.rod(o-Z*.102f,o+Z*.102f,.453f,0x9babb0|metal,26);
        m.rod(o-Z*.112f,o+Z*.112f,.384f,iron,24);
        m.rod(o-Z*.126f,o+Z*.126f,.139f,steel,16);
        for(int j=0;j<8;j++) {
            Vec3 d{std::cos(j*pi/4),std::sin(j*pi/4),0};
            m.beam(o+d*.13f,o+d*.343f,.25f,.053f,0x56636c|metal,Z);
        }
    }
}
void door(Mesh& m) {
    m.block({}, {1.302f,2.715f,.102f},vermilion);
    for (float x:{-.57f,.57f}) m.block({x,0,0},{.079f,2.716f,.137f},burgundy);
    for(float y:{-1.24f,-.785f,1.239f}) m.block({0,y,0},{1.26f,.046f,.122f},gold);
    m.block({0,.67f,0},{.937f,.742f,.126f},trunk);
    m.block({0,.67f,0},{.788f,.592f,.142f},glass);
    m.block({0,.673f,0},{.035f,.612f,.162f},brass);
    for(float s:{-1.f,1.f}) envelope(m,{0,-.267f,.078f*s},.68f,s);
    m.block({.485f,-.263f,0},{.068f,.379f,.218f},brass);
}
void car(Mesh& m) {
    m.block({0,1.147f,0},{10.22f,.482f,2.313f},iron);
    m.block({0,1.442f,0},{10.287f,.198f,2.618f},trunk);
    m.block({0,4.128f,0},{10.158f,.424f,2.694f},burgundy);
    m.block({0,2.616f,0},{2.59f,2.477f,.156f},trunk);
    for(float s:{-1.f,1.f}) {
        m.block({s*3.179f,2.735f,0},{3.778f,2.638f,2.57f},burgundy);
        m.block({s*5.053f,2.81f,0},{.145f,2.998f,2.621f},vermilion);
        m.block({s*5.135f,2.679f,0},{.079f,2.402f,1.23f},timber);
        m.block({s*5.212f,3.119f,0},{.081f,.874f,.79f},glass);
        m.block({s*5.231f,1.313f,0},{.891f,.341f,.36f},iron);
        for(float z:{-1.f,1.f}) {
            m.rod({s*4.994f,1.429f,z*.952f},{s*5.333f,1.429f,z*.952f},.136f,steel);
            m.rod({s*5.334f,1.429f,z*.952f},{s*5.406f,1.429f,z*.952f},.211f,iron,16);
            m.rod({s*5.113f,2.015f,z*1.089f},{s*5.222f,2.015f,z*1.089f},.139f,glow|0xff3a17);
        }
        m.block({s*3.307f,1.022f,0},{2.384f,.229f,1.313f},steel);
        for(float z:{-1.f,1.f}) {
            Vec3 o{s*3.175f,2.575f,z*1.298f};
            m.block(o+Y*.846f,{3.74f,1.161f,.075f},cream);
            m.block(o-Y*.422f,{3.614f,.944f,.065f},vermilion);
            for(float h:{-.886f,.175f,1.462f})
                m.block(o+Y*h,{3.745f,.058f,.111f},gold);
            for (int k=-1;k<=1;k++) {
                Vec3 w=o+X*(k*1.187f)+Y*.85f;
                m.block(w,{.948f,.971f,.152f},trunk);
                m.block(w+Z*(z*.078f),{.812f,.819f,.041f},glass);
                m.block(w+Z*(z*.113f),{.053f,.838f,.043f},gold);
            }
            m.sign(o-Y*.384f+Z*(z*.052f),X*(z*1.424f),Y*.367f,3);
            m.block(o+X*(s*1.777f),{.053f,2.86f,.112f},brass);
        }
        for(int j=0;j<3;j++) {
            package(m,{-.756f+j*.74f,1.853f,.812f*s},.693f);
            if(j) package(m,{-.66f+j*.629f,2.464f,.724f*s},.627f);
        }
        m.block({0,4.176f,s*1.387f},{10.308f,.079f,.083f},gold);
        m.block({0,1.541f,s*1.346f},{10.308f,.068f,.092f},brass);
        for(int j=0;j<2;j++) m.block({0,1.297f-j*.225f,s*1.382f},{1.874f,.076f,.261f},steel);
        for(float x:{-3.356f,3.356f}) {
            m.block({x,1.15f,s*1.065f},{2.433f,.261f,.141f},iron);
            for(float dx:{-.737f,.737f})
                m.block({x+dx,.917f,s*1.087f},{.345f,.452f,.194f},steel);
        }
    }
    for(int i=-6;i<6;i++) {
        auto ridge=[](int k) {return Vec3{0,4.583f-.342f*k*k/36.f,k*.247f};};
        m.beam(ridge(i),ridge(i+1),.155f,10.571f,0x344d54|metal,X);
    }
    for(int j=-2;j<=2;j++)
        m.block({j*1.882f,4.689f,0},{.51f,.212f,.693f},iron);
}
void props(std::map<std::string,Mesh>& sets) {
    car(sets["car"]);wheel(sets["wheel"]);door(sets["door"]);
    sailboat(sets["sail"]);balloon(sets["balloon"],0xdf442d,0xffb83c);
    balloon(sets["air"],0x1a897a,0xffda70);
    auto& rotor=sets["rotor"];
    for(int j=0;j<4;j++) {
        rotor.local=aroundZ({},j*pi*.5f);
        rotor.block({0,2.637f,0},{.16f,5.69f,.202f},trunk);
        rotor.block({.603f,3.446f,0},{1.073f,3.921f,.063f},0xffe5a9);
        for(int k=0;k<6;k++) rotor.block({.579f,1.55f+k*.76f,.053f},{1.276f,.05f,.063f},timber);
    }
    rotor.local={};rotor.rod(-.2f*Z,.35f*Z,.419f,red,16);
    auto& letter=sets["letter"];
    for(float sign:{-1.f,1.f}) envelope(letter,{},1,sign);
    auto& wing=sets["wing"];
    wing.tri({0,0,.081f},{.636f,.16f,.23f},{1.34f,.071f,.04f},ivory);
    wing.tri({0,0,-.132f},{0,0,.082f},{.636f,.16f,.228f},ivory);
    for (auto p:std::vector<std::pair<std::string,Ink>>{{"green",0x2fff89},{"red",0xff2c18},{"off",0x172529}}) {
        auto& l=sets[p.first];
        l.rod({},{.082f,0,0},.218f,p.second|(p.first=="off"?enamel:glow),18);
    }
    auto& blade=sets["blade"];
    for(float side:{-1.f,1.f}) blade.block({3.267f,0,.82f*side},{6.534f,.105f,.124f},0xf9b03c|metal);
    auto& star=sets["spark"];
    star.oval({}, {.078f,.159f,.077f},0xffca39|glow,4,2);
}
} // namespace stock
