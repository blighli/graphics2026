#include "dispatch.hpp"

float Dispatch::target() const {
    if (leg==0) return rail.stop();
    return rail.length()+(leg==1 ? Rail::depot : rail.stop());
}
float Dispatch::departure() const {
    if (leg==0) return Rail::depot;
    return leg==1 ? rail.stop() : rail.length()+Rail::depot;
}

void Dispatch::resetTrail() {
    trail.fill(s);cursor=0;
}
void Dispatch::record() {
    cursor=(cursor+1)%historySize;trail[cursor]=s;
}
double Dispatch::past(float seconds) const {
    float n=std::clamp(seconds/dt,0.f,float(historySize-2));
    int a=(cursor-int(n)+historySize)%historySize,b=(a+historySize-1)%historySize;
    return trail[a]+(trail[b]-trail[a])*(n-int(n));
}

void Dispatch::title() {
    mode=Mode::Title;
    pause=help=autoDrive=usedAuto=braking=powering=emergency=false;
    speed=elapsed=stopped=delivery=toast=whistle=night=nightTarget=0;
    clock=0; s=Rail::south+88;
    camera=leg=retries=0;
    branch=1;switchBlend=1;
    hud=true;scores={};errors={};
    resetTrail();
}

void Dispatch::start(bool demo) {
    title();
    mode=Mode::Driving;
    s=departure();
    resetTrail();
    usedAuto=autoDrive=demo;
    if (demo) horn();
}
void Dispatch::retry() {
    mode=Mode::Driving; ++retries;
    s=departure();speed=delivery=stopped=0;
    resetTrail();
    braking=powering=emergency=pause=help=false;
    if (forkLeg()) branch=1-desired();
    switchBlend=float(branch);
    message(L"已返回出发站，保留已投递的邮件");
}
void Dispatch::toggleAuto() {
    if (mode==Mode::Title) { start(true); return; }
    if (mode==Mode::Failed) { retry(); autoDrive=false; }
    if (mode==Mode::Finished) { start(true); return; }
    autoDrive=!autoDrive;
    usedAuto|=autoDrive;
    message(autoDrive ? L"自动驾驶中，操作动力或制动可接管" : L"已切换为手动驾驶");
}
void Dispatch::setSwitch() {
    if (!canSwitch()) { message(forkLeg()? L"已锁定道岔" : L"本段直达青岚站，无需切换");return; }
    branch=1-branch;
    message(branch==0? L"道岔已指向白帆港" : L"道岔已指向红枫镇");
}
void Dispatch::light() {
    nightTarget=nightTarget<.25f ? .52f : nightTarget<.8f ? 1.f : 0.f;
}
void Dispatch::horn() { whistle=1.12f; }
void Dispatch::fail(Failure why) {
    mode=Mode::Failed;failure=why;speed=0;
    powering=braking=emergency=false;
    toast=0;
}

void Dispatch::approach(Controls cmd) {
    if (autoDrive && (cmd.brake || cmd.power || cmd.emergency)) toggleAuto();
    if (autoDrive) {
        if (canSwitch() && switchDistance()<86 && branch!=desired()) setSwitch();
        // 根据实时速度反算制动点。中途接管时可用紧急制动补偿晚刹。
        float delta=remaining()-brakingDistance();
        cmd.emergency=delta<-1.1f && remaining()>0 && speed>1;
        cmd.brake=delta<.25f;
        cmd.power=!cmd.brake && remaining()>.25f;
    }
    emergency=cmd.emergency;
    braking=emergency || cmd.brake;
    powering=cmd.power && !braking;
    float accel=powering ? 2.35f-.025f*speed-.0032f*speed*speed : -.17f-.0016f*speed*speed;
    if (braking) accel=emergency ? -emergencyDecel : -decel;
    float prev=speed;
    speed=std::clamp(speed+accel*dt,0.f,speedLimit);
    s+=.5*(prev+speed)*dt;

    if (forkLeg() && switchDistance()<-22 && branch!=desired()) { fail(Failure::WrongRoute); return; }
    if (remaining() < -tolerance) { fail(Failure::Overrun); return; }
    bool parked=std::abs(remaining())<=tolerance && speed<.08f && !powering;
    stopped=parked ? stopped+dt : 0;
    if (stopped>=dwell) {
        mode=Mode::Unloading;
        braking=emergency=false; speed=0; delivery=0; toast=0;
        errors[leg]=-remaining();
        scores[leg]=std::max(0,100-int(std::round(std::abs(remaining())*10))-std::min(25,retries*5));
    }
}

void Dispatch::step(Controls cmd) {
    if (pause || help) return;
    clock+=dt;
    toast=std::max(0.f,toast-dt);whistle=std::max(0.f,whistle-dt);
    switchBlend+=std::clamp(float(branch)-switchBlend,-dt*3,dt*3);
    night+=std::clamp(nightTarget-night,-dt*.17f,dt*.17f);
    if (mode==Mode::Title) {
        // 封面在桥上向前行驶，周期结束后淡出重置。
        s=Rail::south+88+std::fmod(clock,18.)*2.85;
        if(s<trail[cursor]-1 || clock<dt*1.5) {
            for(int k=0;k<historySize;k++) trail[(cursor+historySize-k)%historySize]=s-(k+1)*dt*2.85;
        }
        record();
        speed=2.85f;
        return;
    }
    if (mode==Mode::Driving) {
        elapsed+=dt;
        approach(cmd);
    } else if (mode==Mode::Unloading) {
        delivery+=dt;
        if (delivery>=duration) {
            delivery=0;
            if (leg==2) {mode=Mode::Finished;record();return;}
            ++leg; retries=0; stopped=0;
            mode=Mode::Driving;
            if (autoDrive) { nightTarget=leg==1 ? .52f : 1.f; horn(); }
            else message(L"投递完成，按住 W 前往下一站",2.8f);
        }
    }
    record();
}
