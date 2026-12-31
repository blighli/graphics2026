#include "camera.hpp"

View Camera::view(const Dispatch& g) const {
    auto pose=g.rail.at(g.s,g.branch);
    Vec3 o=pose.pos,F=pose.forward,L=pose.left();
    if(g.mode==Mode::Title) {
        float u=std::sin(float(g.clock)*pi/9);
        Vec3 offset=F*(11.f+u*1.9f)+L*16.1f;
        Vec3 right=unit(cross(-offset,Y));
        return {o+offset+Y*(4.72f+.78f*u),o-right*4.42f+Y*3.75f,39.f};
    }
    if(g.mode==Mode::Unloading) {
        Vec3 a=carriage(g).point({0,2.52f,0}),b=stations[g.destination()].box();
        Vec3 p=mix(a,b,.56f);
        return {b-F*(4.55f-.3f*g.delivery)+Z*stations[g.destination()].side*4.21f+Y*1.81f,
                p+Y*.56f,40.f};
    }
    if(g.mode==Mode::Finished) {
        float a=float(g.clock)*.13f;
        return {o+Vec3{35*std::sin(a),20,36*std::cos(a)},o+3*Y,49.f};
    }
    if(g.camera==2) {
        Vec3 eye=locomotive(g).point({1.68f,3.61f,1.85f});
        Vec3 look=unit(g.rail.at(g.s+20,g.branch).pos-o);
        Vec3 forward=look*std::cos(yaw)+cross(Y,look)*std::sin(yaw);
        return {eye,eye+forward-Y*std::tan(std::clamp(pitch+.135f,-1.2f,1.2f)),
                std::clamp(68*zoom,42.f,85.f)};
    }
    if(g.camera==3) {
        float a=std::clamp(.96f+pitch,.19f,1.53f);
        Vec3 center=mix({0,0,0},o,clamp01((1-zoom)*1.8f));
        Vec3 side=dir(yawMatrix(yaw),Z);
        return {center+262*zoom*(Y*std::sin(a)+side*std::cos(a)),center,45.f};
    }
    // 默认机位在道岔前绕到列车后上方，便于读两条支线的信号。
    float d=g.switchDistance();
    float rear=g.camera==1?1.f:g.forkLeg()?smooth(128,54,d)*(1-smooth(-8,-55,d)):0;
    float angle=mix(.50f,-pi*.5f,rear);
    if(g.camera==0 && g.leg==2 && d<-8) angle=-pi-angle;
    float h=std::clamp(mix(.275f,.495f,rear)+pitch,.012f,1.49f);
    float radius=std::max(mix(17.3f,25.5f,rear)*zoom,5.9f);
    Vec3 aim=o+F*mix(-2.96f,3.9f,rear)+Y*mix(2.32f,1.68f,rear);
    Vec3 dir0=L*std::cos(angle+yaw)+F*std::sin(angle+yaw);
    Vec3 eye=aim+radius*(dir0*std::cos(h)+Y*std::sin(h));
    if(g.camera==0 && (std::abs(o.x)>77 || o.z<-12)) {
        float rise=smooth(77,108,std::abs(o.x))*(1-rear)*4.7f;
        eye.y+=rise;
    }
    eye.y=std::max(eye.y,land::height(eye.x,eye.z)+1.23f);
    return {eye,aim,mix(42,51,rear)};
}
