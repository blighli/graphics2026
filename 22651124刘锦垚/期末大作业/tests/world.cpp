#include "camera.hpp"
#include "motion.hpp"
#include <iostream>
#include <stdexcept>
#ifdef _WIN32
#include "sound.hpp"
#endif

namespace {
void test(bool ok,const char* msg) { if(!ok) throw std::runtime_error(msg); }
bool finite(Vec3 p) {return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);}
}
int main() {
    Rail rail;
    Scene scene("assets",rail);
    size_t total=0;
    auto validate=[&](const Shape& s) {
        test(s.start>=0 && s.count>0 && s.count%3==0,"triangle list");
        test(size_t(s.start+s.count)<=scene.data.size(),"VBO range");
        test(s.bounds.radius>0 && finite(s.bounds.center),"bounding sphere");
        for(int i=s.start;i<s.start+s.count;i++) {
            auto& p=scene.data[i];
            test(finite(p.p) && finite(p.n) && std::isfinite(p.u+p.v),"non-finite vertex");
            test(length(p.p-s.bounds.center)<=s.bounds.radius+.001f,"bounds");
            test(length(p.n)>.96f && length(p.n)<1.04f,"invalid normal");
        }
        total+=s.count;
    };
    for(auto& s:scene.chunks) validate(s);
    for(auto& s:scene.engine) {test(s.name!="Railway","duplicate rails");validate(s);}
    for(auto& item:scene.moving)validate(item.second);
    test(total==scene.data.size(),"geometry coverage");
    std::cout<<"Mesh library: "<<total/3<<" triangles; "<<scene.chunks.size()
             <<" static blocks, "<<scene.engine.size()<<" locomotive groups\n";

    // 曲柄到滑块的长度恒定，两侧相差四分之一周。
    float lengthError=0;
    for(int i=0;i<=720;i++) for(auto side:{"A","B"}) {
        float theta=i*pi/180;
        Vec3 a=motion::transform(std::string("Coupler")+side,theta).point(motion::hub);
        Vec3 b=motion::transform(std::string("Slide")+side,theta).point(motion::hub-X*motion::rod);
        lengthError=std::max(lengthError,std::abs(length(a-b)-motion::rod));
    }
    test(lengthError<.00001f,"rod constraint");
    std::cout<<"Crank constraint, max absolute error "<<lengthError<<" m\n";
    Dispatch g(rail);
    Camera cam;
    g.start(true);
    int stops=0;
    for(int i=0;i<120*120 && g.mode!=Mode::Finished;i++) {
        if(i%12==0) {
            for(g.camera=0;g.camera<4;g.camera++) {
                View v=cam.view(g);
                test(v.fov>10 && v.fov<105 && finite(v.eye) && finite(v.aim),"camera");
                test(length(cross(Y,v.aim-v.eye))>.005f,"singular view");
            }
            g.camera=0;
            for(auto& actor:scene.instances(g)) {
                test(finite(actor.pose.point(actor.shape.bounds.center)),"world transform");
            }
        }
        if(g.mode==Mode::Unloading && g.delivery==0) {
            ++stops;
            Vec3 p=carriage(g).point({}),b=stations[g.destination()].box();
            test(std::abs(p.x-b.x)<Dispatch::tolerance && std::abs(std::abs(p.z-b.z)-3.48f)<.01f,"door alignment");
            float t=g.delivery;g.delivery=1.6f;
            test(g.openAmount()>.99f && letterPosition(g).y>4,"open door");
            g.delivery=2.62f;
            test(length(letterPosition(g)-b)<.001f,"envelope delivery");
            g.delivery=t;
        }
        g.step({});
    }
    test(stops==3 && g.mode==Mode::Finished,"all deliveries");
#ifdef _WIN32
    EngineSound fx;
    g.start(true);
    std::int16_t buf[2400]{};
    fx.render(g,buf,2400);
    test(*std::max_element(buf,buf+2400)>1500,"synthesized whistle");
    fx.render(g,buf,2400,true);
    test(*std::max_element(buf+2000,buf+2400)==0,"mute fade");
#endif
    std::cout<<"PASS: finite geometry, rods, camera frames, doors, mailboxes\n";
}
