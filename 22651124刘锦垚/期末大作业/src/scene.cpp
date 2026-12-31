#include "scene.hpp"
#include "motion.hpp"
#include <limits>

namespace {
Ink paint(const Material& m) {
    const auto& n=m.name;
    auto pack=[](float f){return Ink(std::lround(255*std::pow(clamp01(f),1/2.2f)));};
    Ink c=(pack(m.diffuse.x)<<16)|(pack(m.diffuse.y)<<8)|pack(m.diffuse.z);
    if(n=="Glass") return 0xffeaa3|lamp;
    if(n=="Ruby" || n=="Fire") return c|glow;
    if(n=="Timber" || n=="Timber2" || n=="Oak") return c|wood;
    if(n=="Jade" || n=="DeepJade" || n=="Vermilion" || n=="Enamel" || n=="Pine") return c|enamel;
    if(n=="Ivory" || n=="Black") return c;
    return c|metal;
}
float doorSide(const Dispatch& g) {
    return dir(carriage(g),Z).z*stations[g.destination()].side>0 ? 1.f:-1.f;
}
} // namespace

Shape Scene::store(const std::string& name,const std::vector<Point>& points) {
    Vec3 lo{1e6f,1e6f,1e6f},hi=-lo;
    for(auto& v:points) {
        auto p=v.p;
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    Shape s{name,int(data.size()),int(points.size()),{(lo+hi)*.5f,length(hi-lo)*.5f}};
    data.insert(data.end(),points.begin(),points.end());
    return s;
}
Scene::Scene(const fs::path& assets,const Rail& rail) {
    data.reserve(2200000);
    for(auto build:{land::build,land::track,land::towns}) {
        Mesh m;
        build(m,rail);
        auto& v=m.vertices;
        std::map<std::pair<int,int>,std::vector<Point>> tiles;
        for(size_t i=0;i<v.size();i+=3) {
            Vec3 p=(v[i].p+v[i+1].p+v[i+2].p)/3;
            auto& t=tiles[{int(std::floor(p.x/32)),int(std::floor(p.z/32))}];
            t.insert(t.end(),v.begin()+i,v.begin()+i+3);
        }
        std::vector<Point>().swap(v);
        for(auto& tile:tiles) chunks.push_back(store("land",tile.second));
    }
    {
        const Model loco=loadObj(assets/"qinglan.obj");
        std::map<std::string,Mesh> sets;
        for(auto& b:loco.batches) {
            if(b.group=="Railway") continue;
            auto& m=sets[b.group];
            Ink c=paint(loco.materials.at(b.material));
            for(int i=0;i<b.count;i++) {
                const auto& v=loco.vertices[b.first+i];
                m.point(v.position,v.normal,c);
            }
        }
        for(auto& p:sets) engine.push_back(store(p.first,p.second.vertices));
    }
    std::map<std::string,Mesh> objects;
    stock::props(objects);
    for(auto& obj:objects) moving.emplace(obj.first,store(obj.first,obj.second.vertices));
}

Mat4 locomotive(const Dispatch& g) {return g.rail.vehicle(g.s,g.branch,1.82f).matrix();}
Mat4 carriage(const Dispatch& g) {return g.rail.vehicle(g.s-coachGap,g.branch,3.32f).matrix();}
Vec3 letterPosition(const Dispatch& g) {
    Vec3 a=carriage(g).point({0,2.51f,doorSide(g)*1.51f}),b=stations[g.destination()].box();
    float u=smooth(.64f,2.61f,g.delivery);
    return mix(a,b,u)+Y*(1.82f*4*u*(1-u));
}
std::vector<Instance> Scene::instances(const Dispatch& g) const {
    std::vector<Instance> out;
    out.reserve(112);
    float t=float(g.clock);
    auto put=[&](const char* name,const Mat4& m) {out.push_back({moving.at(name),m});};
    Mat4 L=locomotive(g),B=carriage(g);
    for(auto& shape:engine) {
        Mat4 M=L;
        const auto& n=shape.name;
        if(n.size()==6 && n.compare(0,5,"Truck")==0 && n[5]>='0' && n[5]<='2') {
            float x=motion::trucks[n[5]-'0'];
            M=g.rail.at(g.s-x,g.branch).matrix()*translate(-X*x);
        }
        out.push_back({shape,M*motion::transform(n,g.wheelAngle())});
    }
    put("car",B);
    for(float q:{1.f,-1.f}) for(float side:{1.f,-1.f}) {
        float a=(g.mode==Mode::Unloading && side==doorSide(g)) ? g.openAmount():0;
        put("door",B*translate({q*(.65f+1.25f*a),2.842f,side*1.391f}));
        float x=q*3.356f+side*.737f;
        auto axle=g.rail.at(g.s-coachGap-x,g.branch).matrix();
        put("wheel",axle*translate(Y*.853f)*aroundZ({},float((g.s-Rail::depot)/.453)));
    }
    if(g.mode==Mode::Unloading) {
        float u=g.delivery,k=smooth(.34f,.76f,u)*(1-smooth(2.16f,2.64f,u));
        if(k>.001f) put("letter",translate(letterPosition(g))*aroundZ({},.20f*std::sin(u*4.6f))*scale(k));
        float a=(u-2.36f)*1.06f;
        if(a>0 && a<1) for(int i=0;i<19;i++) {
            float b=i*2.40f;
            Vec3 p=stations[g.destination()].box()+Vec3{a*1.77f*std::cos(b),a*(6.f+i%4*.61f-6.2f*a),a*1.34f*std::sin(b)};
            put("spark",translate(p)*aroundZ({},a*9+b)*scale(1-a));
        }
    }
    put("rotor",translate({-30,8.8f,-68.04f})*aroundZ({},-.67f*t));
    for(int j=0;j<3;j++) {
        float a=t*(.055f-.01f*j)+j*2.05f;
        put("sail",translate({-14+42*std::sin(a),sea+.096f*std::sin(2*t+j),11+19*std::cos(a)})*
                   yawMatrix(std::atan2(19*std::sin(a),42*std::cos(a)))*spinX(.11f*std::sin(1.62f*t+j)));
    }
    put("balloon",translate({29+16*std::sin(t*.07f),13.58f+1.34f*std::sin(t*.32f),-8+9*std::cos(t*.073f)})*yawMatrix(t*.18f));
    put("air",translate({-68+12*std::sin(t*.086f),29+3*std::sin(t*.21f),-34})*scale(.81f));
    for(int j=0;j<7;j++) {
        float a=.127f*t+j*.146f;
        Vec3 p{-9+52*std::cos(a),11+std::sin(a*5)+j%3*1.36f,11+(31+j%3*3)*std::sin(a)};
        for(float side:{0.f,pi})
            put("wing",translate(p)*yawMatrix(-a+side)*aroundZ({},.42f*std::sin(t*5-j*.84f))*scale(.64f));
    }
    for(int k=0;k<2;k++) {
        Vec3 p=g.rail.at(Rail::fork+16,k).pos+Z*(k==0?3.12f:-3.12f);
        put(g.branch==k?"green":"off",translate(p-X*.384f+Y*4.47f));
        put(g.branch==k?"off":"red",translate(p-X*.384f+Y*3.79f));
    }
    put("blade",translate({-73,.395f,-44})*yawMatrix((g.switchBlend*2-1)*.09f));
    return out;
}
