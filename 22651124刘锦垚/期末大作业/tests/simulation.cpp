#include "dispatch.hpp"
#include "motion.hpp"
#include <stdexcept>
#include <iostream>
#include <iomanip>

void require(bool condition,const char* msg) {
    if (!condition) throw std::runtime_error(msg);
}

int main() {
    Rail rail;
    std::cout<<std::fixed<<std::setprecision(5)<<"Circuit "<<rail.length()
             <<" m, fork "<<rail.fork<<" m, platform "<<rail.stop()<<" m\n";
    float error=0, worst=0;
    for (int branch=0;branch<2;++branch) {
        for (int i=-200;i<int(rail.length()*100);i++) {
            double s=i*.01;
            auto a=rail.at(s,branch),b=rail.at(s+.1,branch);
            error=std::max(error,std::abs(length(a.pos-b.pos)-.1f));
            require(std::abs(length(a.forward)-1)<.0001f,"non-unit tangent");
            require(dot(a.forward,b.forward)>.999f,"kink");
            auto body=rail.vehicle(s,branch,1.82f).matrix();
            for (float x:motion::drivers) {
                float d=length(body.point({x,0,0})-rail.at(s-x,branch).pos);
                worst=std::max(worst,d);
            }
        }
    }
    std::cout<<"Arc error / 0.1 m "<<error<<" m; driver offset "<<worst<<" m\n";
    require(error<.0002f && worst<.075f,"rail geometry");
    Dispatch g(rail);
    g.start(true);
    for (int i=0;i<120*160 && g.mode!=Mode::Finished;++i) g.step({});
    std::cout<<"Auto "<<g.elapsed<<" s; errors ";
    for (auto e:g.errors) {std::cout<<e<<" ";require(std::abs(e)<.45f,"autopilot accuracy");}
    std::cout<<"points "<<g.total()<<"/300\n";
    require(g.mode==Mode::Finished && g.total()>=285 && g.usedAuto,"autopilot");
    g.start(false);
    g.pause=true;
    for (int i=0;i<120;++i) g.step({true});
    require(g.s==g.departure() && g.speed==0 && g.elapsed==0,"pause");
    g.pause=false;
    for (int i=0;i<120*40 && g.mode==Mode::Driving;++i) g.step({true});
    require(g.mode==Mode::Failed && g.failure==Failure::WrongRoute,"wrong switch");
    g.retry();g.setSwitch();
    for (int i=0;i<120*40 && g.mode==Mode::Driving;++i) g.step({true});
    require(g.mode==Mode::Failed && g.failure==Failure::Overrun,"missed stop");
    g.retry(); g.setSwitch();
    for (int i=0;i<120*160 && g.mode!=Mode::Finished;++i) {
        if (g.canSwitch() && g.branch!=g.desired()) g.setSwitch();
        bool brake=g.remaining()<g.brakingDistance()+.35f;
        g.step({!brake,brake});
    }
    require(g.mode==Mode::Finished && !g.usedAuto && g.total()>265,"manual route");
    g.start(true);g.step({true});require(!g.autoDrive && g.powering,"takeover");
    g.s=g.rail.fork-10;int original=g.branch;g.setSwitch();require(g.branch==original,"switch lock");
    g.start(false);g.step({true,true,true});
    require(g.emergency && !g.powering && g.speed==0,"brake priority");
    // 用不同的控制采样频率重复完整行程。物理积分始终保持 120 Hz。
    for(int interval:{1,2,4,8,12}) {
        g.start(false);
        for(int frame=0;frame<180*120/interval && g.mode!=Mode::Finished;++frame) {
            if(g.canSwitch() && g.branch!=g.desired() && g.switchDistance()<60) g.setSwitch();
            bool service=g.remaining()<=g.brakingDistance()+.35f;
            for(int j=0;j<interval;++j) g.step({!service,service,false});
        }
        require(g.mode==Mode::Finished && !g.usedAuto && g.total()>250,"sampled driver");
        std::cout<<"Scripted manual input "<<120/interval<<" Hz: "<<g.total()<<"/300\n";
    }
    g.start(false);g.setSwitch();
    for(int i=0;i<120;++i)g.step({true});
    double old=g.s;
    for(int i=0;i<180;++i)g.step({true});
    require(std::abs(g.past(1.5f)-old)<.0001,"steam history");
    old=g.s;double time=g.clock;
    g.help=true;g.step({true});
    require(g.s==old && g.clock==time,"manual pauses simulation");
    g.help=false;g.s=g.target()-4;g.speed=0;
    for(int i=0;i<65;++i)g.step({});
    require(g.mode==Mode::Driving,"must dwell");
    for(int i=0;i<3;++i)g.step({});
    require(g.mode==Mode::Unloading && g.scores[0]==60,"stop exactly at boundary");
    for(int i=0;i<432;++i)g.step({});
    require(g.leg==1 && !g.canSwitch(),"direct train");
    g.retry();require(g.scores[0]==60 && g.retries==1,"prior score retained");
    g.s=g.target();g.speed=0;
    for(int i=0;i<68;++i)g.step({});
    require(g.mode==Mode::Unloading && g.scores[1]==95,"retry deduction");
    g.start(false);g.setSwitch();g.s=g.target()-4.01;g.speed=0;
    for(int i=0;i<85;++i)g.step({});
    require(g.mode==Mode::Driving,"short stop is outside zone");
    g.s=g.target()+4.01;g.step({});
    require(g.mode==Mode::Failed && g.failure==Failure::Overrun,"overrun boundary");
    g.toggleAuto();
    require(g.autoDrive && g.mode==Mode::Driving && g.retries==1,"retry with automation");
    std::cout<<"PASS: route, braking, delivery, score, pause, lock, retry, manual takeover, history\n";
}
