#include "interaction.hpp"
#include <algorithm>
#include <stdexcept>

int Interaction::detect(glm::vec3 eye,glm::vec3 direction) const {
    int found=0;
    float closest=100;
    for(int i=0;i<3;i++) {
        const auto& box=boxes[i];
        const bool retain=target==i+1;
        // 按到最近表面的距离筛选，长卷两端与中间使用相同的触发距离。
        float distance=glm::length(eye-glm::clamp(eye,box.low,box.high));
        if(distance>(i==1?3.45f:2.12f)+(retain?.24f:0.f)) continue;
        float pad=(retain?.22f:.095f);
        // 射线与三个轴向平板的参数区间取交集，平行时单独判断是否在板内。
        float enter=0,exit=10;
        for(int k=0;k<3;k++) {
            float a=box.low[k]-pad-eye[k], b=box.high[k]+pad-eye[k];
            if(std::abs(direction[k])<1e-6f) {
                if(a>0 || b<0) exit=-1;
                continue;
            }
            a/=direction[k]; b/=direction[k];
            enter=std::max(enter,std::min(a,b));
            exit=std::min(exit,std::max(a,b));
        }
        if(enter<=exit && enter<closest && (enter>0 || glm::dot(glm::clamp(eye,box.low,box.high)-eye,direction)>0)) {
            closest=enter; found=i+1;
        }
    }
    return found;
}

void checkInteraction() {
    Interaction x;
    x.boxes[0]={{-3.1,.81,-.4},{-2.2,2.03,.4}};
    x.boxes[1]={{-3.97,1.06,-6.94},{3.97,2.94,-6.69}};
    x.boxes[2]={{2.28,.81,-.4},{3.02,1.66,.4}};
    auto expect=[&](glm::vec3 pos,glm::vec3 dir,int id) {
        if(x.detect(pos,glm::normalize(dir))!=id) throw std::runtime_error("交互判定错误");
    };
    for(int i=0;i<3;i++){
        glm::vec3 eye(i==0?-2.65f:i==1?3.8f:2.65f,1.6f,i==1?-4.f:2.f);
        expect(eye,{0,0,-1},i+1);
        expect(eye,{0,0,1},0);
        expect(eye,{0,1,0},0);
        expect(eye+glm::vec3(0,0,4),{0,0,-1},0);
    }
    expect({-3.8,1.6,-4},{0,0,-1},2);
    expect({-2.65,1.6,2.65},{0,0,-1},0);
    x.target=1;
    expect({-2.65,1.6,2.65},{0,0,-1},1);
}
