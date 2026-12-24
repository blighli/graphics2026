#include "navigation.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
Layout::Layout(int width,int height,bool scroll,bool clean,float reveal):info(reveal) {
    unit=std::min(width/1080.f,height/800.f);
    w=width/unit; h=height/unit;
    vx=vy=0; vw=width; vh=height;
    float bh=std::min(76.f,w*.054f);
    bar={w*.043f,h-96-bh,w*.914f,bh};
    button={w-w*.044f-315,39,142,50};
    if(!clean) {
        if(scroll) {
            vx=int(.023f*width); vw=width-2*vx;
            vy=int((h-bar.y+30+info*159)*unit);
            vh=height-vy-int(116*unit);
        } else {
            vw=int(width*.65f);
            vy=int(79*unit);
            vh=height-vy-int(21*unit);
        }
    }
    vw=std::max(1,vw); vh=std::max(1,vh);
    aspect=float(vw)/vh;
}
glm::vec2 Layout::cursor(double x,double y,int ww,int wh) const {
    // GLFW 光标单位为逻辑点，同一比例换算到布局坐标，避免重复乘 Retina 倍率。
    return {x*w/std::max(1,ww),y*h/std::max(1,wh)};
}
int Layout::arrow(glm::vec2 p) const {
    if(std::abs(p.y-(h-46))>24) return 0;
    if(std::abs(p.x-(w-127))<26) return -1;
    return std::abs(p.x-(w-61))<26 ? 1 : 0;
}
ScrollMap::ScrollMap(bool full,glm::vec2 surface,float distance,float fov,float aspect)
    :fraction(full?1:detail),size(surface),span(glm::vec2(aspect,1)*2.f*distance*std::tan(fov*.5f)) {}
glm::vec2 ScrollMap::center(glm::vec2 target) const {
    return .5f+target/size*glm::vec2(fraction,-1);
}
glm::vec2 ScrollMap::target(glm::vec2 point) const {
    // 限制视口边缘而非中心，完整入镜时该轴固定居中。
    auto margin=glm::max((size-span)*.5f,glm::vec2(0));
    return glm::clamp((point-.5f)*size/glm::vec2(fraction,-1),-margin,margin);
}
Rect ScrollMap::window(glm::vec2 pos) const {
    // 画芯上的视口跨度换算到全卷比例，局部模型仅占中间约五分之一。
    auto extent=glm::min(span/size,glm::vec2(1))*glm::vec2(fraction,1);
    auto start=center(target(center(pos)))-extent*.5f;
    return {start.x,start.y,extent.x,extent.y};
}
float ScrollMap::matchingZoom(const ScrollMap& next) const {
    return glm::clamp((next.span.x/next.size.x*next.fraction)/(span.x/size.x*fraction),1.f,48.f);
}
void checkNavigation() {
    auto check=[](bool ok){if(!ok) throw std::runtime_error("长卷坐标回归失败");};
    for(auto dim:{glm::ivec2(2560,1600),glm::ivec2(1640,1360),glm::ivec2(1080,1900)}) {
        Layout l(dim.x,dim.y,true,false);
        auto mid=l.cursor(dim.x*.25,dim.y*.25,dim.x/2,dim.y/2);
        check(glm::length(mid-glm::vec2(l.w,l.h)*.5f)<.001f);
        check(l.bar.contains({mid.x,l.bar.y+2}));
        Layout clean(dim.x,dim.y,true,true);
        check(clean.vw==dim.x && clean.vh==dim.y && l.vh<clean.vh);
        for(float zoom:{1.f,2.f,10.f,48.f}) {
            float fov=2*std::atan(.55f/(zoom*l.aspect));
            ScrollMap m(true,{2,.08},2,fov,l.aspect);
            auto box=m.window({0,0});
            check(std::abs(box.x+box.w/2-.5f)<.0001f);
            check(std::abs(box.w-std::min(1.f,1.1f/zoom))<.0001f);
            auto left=m.window(m.target({0,.5f})),right=m.window(m.target({1,.5f}));
            check(std::abs(left.x)<.0001f && std::abs(right.x+right.w-1)<.0001f);
            if(zoom>1) for(float x:{.32f,.42f,.5f,.68f})
                check(std::abs(m.center(m.target({x,.5f})).x-x)<.0001f);
            if(zoom==1) {
                ScrollMap local(false,{2,.4},2,fov,l.aspect);
                auto b=local.window({0,0});
                check(std::abs(b.x-.4f)<.0001f && std::abs(b.w-.2f)<.0001f);
                check(std::abs(local.matchingZoom(m)-5)<.002f);
            }
        }
    }
}
