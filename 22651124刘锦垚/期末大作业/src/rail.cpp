#include "rail.hpp"

float Rail::forkOffset(float x) {
    // 两端切线与主线一致，站台区保留 38 米直线。
    return offset*smooth(0,54,73-std::abs(x));
}
Rail::Rail() : arc(samples+1) {
    double sum=0;
    float last=0;
    for (int i=1; i<=samples; ++i) {
        float x=-73.f+146.f*i/samples,y=forkOffset(x);
        sum+=std::hypot(146.0/samples,double(y-last));
        arc[i]=float(sum);
        last=y;
    }
}
float Rail::wrap(double s) const {
    double t=std::fmod(s,double(length()));
    return float(t<0 ? t+length() : t);
}
float Rail::branchX(float meters) const {
    auto p=std::lower_bound(arc.begin(),arc.end(),meters);
    size_t i=std::clamp<size_t>(size_t(p-arc.begin()),1,samples);
    float f=(meters-arc[i-1])/(arc[i]-arc[i-1]);
    return -73+146*((float(i)-1+f)/samples);
}
RailPose Rail::at(double distance,int branch) const {
    float s=wrap(distance);
    if (s<lead) return {{73+s,0,-curveR},X};
    if (s<south) {
        float a=(s-lead)/curveR;
        return {{100+curveR*std::sin(a),0,-curveR*std::cos(a)}, {std::cos(a),0,std::sin(a)}};
    }
    if (s<south+straight) return {{100-(s-south),0,curveR},-X};
    if (s<south+straight+halfTurn) {
        float a=(s-south-straight)/curveR;
        return {{-100-curveR*std::sin(a),0,curveR*std::cos(a)}, {-std::cos(a),0,-std::sin(a)}};
    }
    if (s<fork) return {{-73+(s-fork),0,-curveR},X};
    // 由累计弧长反查横坐标，两条镜像支线共用同一张表。
    float x=branchX(s-fork),sign=branch==0 ? 1.f : -1.f;
    float t=clamp01((73-std::abs(x))/54);
    float slope=(x<0 ? 1.f : -1.f)*offset*6*t*(1-t)/54;
    return {{x,0,-curveR+sign*forkOffset(x)},unit({1,0,sign*slope})};
}

RailPose Rail::vehicle(double s,int branch,float halfBase) const {
    // 先求前后轮组的轨道点，再用两点的弦确定车体朝向。
    Vec3 front=at(s+halfBase,branch).pos,back=at(s-halfBase,branch).pos;
    return {(front+back)*.5f,unit(front-back)};
}

float Rail::clearance(float x,float z) {
    float ax=std::abs(x);
    if (ax>100) return std::abs(std::hypot(ax-100,z)-curveR);
    return std::min(std::abs(z-curveR),std::abs(std::abs(z+curveR)-forkOffset(x)));
}
