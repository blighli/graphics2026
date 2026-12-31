#pragma once
#include "rail.hpp"
#include <array>

enum class Mode { Title, Driving, Unloading, Failed, Finished };
enum class Failure { WrongRoute, Overrun };
struct Controls { bool power=false, brake=false, emergency=false; };
constexpr float coachGap=10.94f;
struct Platform {
    const wchar_t* name;
    const wchar_t* code;
    float x,z,side;
    Vec3 box() const { return {x+(z>0 ? coachGap : -coachGap),2.35f,z+3.48f*side}; }
};
inline constexpr Platform stations[] = {
    {L"青岚站",L"QINGLAN",65,44,-1},
    {L"白帆港",L"BAIFAN",0,-29,1},
    {L"红枫镇",L"HONGFENG",0,-59,-1}
};
inline constexpr int mailStops[3]={1,0,2};

struct Dispatch {
    static constexpr float dt=1.f/120.f, speedLimit=16.f, decel=2.75f, emergencyDecel=5.2f;
    static constexpr float tolerance=4, duration=3.6f, lockAhead=11, dwell=.55f;
    const Rail& rail;
    Mode mode=Mode::Title;
    Failure failure=Failure::Overrun;
    double s=Rail::depot, clock=0;
    float speed=0, elapsed=0, stopped=0, delivery=0;
    float night=0, nightTarget=0, toast=0, whistle=0, switchBlend=1;
    int branch=1, leg=0, retries=0, camera=0;
    bool autoDrive=false, usedAuto=false, pause=false, help=false, hud=true;
    bool braking=false, powering=false, emergency=false;
    std::array<int,3> scores{};
    std::array<float,3> errors{};
    const wchar_t* notice=L"";

    explicit Dispatch(const Rail& r) : rail(r) {}
    int destination() const { return mailStops[leg]; }
    int desired() const { return destination()==1 ? 0 : 1; }
    bool forkLeg() const { return leg!=1; }
    float target() const;
    float departure() const;
    float remaining() const { return float(target()-s); }
    float switchDistance() const { return float(rail.fork+(leg==2 ? rail.length() : 0)-s); }
    bool canSwitch() const { return mode==Mode::Driving && forkLeg() && switchDistance()>lockAhead; }
    float brakingDistance() const { return speed*speed/(2*decel); }
    int total() const { return scores[0]+scores[1]+scores[2]; }
    float openAmount() const { return smooth(.03f,.8f,delivery)*(1-smooth(2.65f,3.45f,delivery)); }
    float wheelAngle() const { return float((s-Rail::depot)/.835 + .32); }
    double past(float seconds) const;
    void start(bool demo);
    void title();
    void retry();
    void toggleAuto();
    void setSwitch();
    void light();
    void horn();
    void message(const wchar_t* str,float seconds=1.7f) { notice=str;toast=seconds; }
    void step(Controls input);
private:
    // 保存最近三秒的里程，烟柱与手动加减速同步。
    static constexpr int historySize=362;
    std::array<double,historySize> trail{};
    int cursor=0;
    void record();
    void resetTrail();
    void approach(Controls);
    void fail(Failure why);
};
