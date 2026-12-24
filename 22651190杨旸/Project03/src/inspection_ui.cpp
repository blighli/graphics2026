#include "controls.hpp"
#include "ui.hpp"
#include "inspection_text.hpp"
#include <algorithm>
#include <cmath>
#include <string>

namespace {
const glm::vec4 ivory(.929,.902,.839,1),gold(.722,.604,.396,1),
    light(.806,.79,.75,1),red(.639,.231,.196,1);
}
void MuseumUI::background(const Layout& l,bool scroll,bool clean) {
    vertices.clear(); opacity=1;
    float center=scroll || clean ? .5f : .325f;
    rect(0,0,l.w,l.h,ivory,{-center*1.75f,-.55f},{1.75f,1.1f},Background);
    submit(l.w,l.h);
}

void MuseumUI::inspect(const Layout& l,int id,bool full,bool clean,bool showHelp,bool front,Rect visible) {
    vertices.clear(); opacity=1;
    float w=l.w,h=l.h;
    const auto& d=descriptions[id-1];
    auto seal=[&](float x,float y,float s) {
        border(x,y,34*s,51*s,1.6f*s,red);
        border(x+3*s,y+3*s,28*s,45*s,.75f*s,red);
        text(U"观",x+17*s,y+21*s,17*s,0,red);
        text(U"物",x+17*s,y+42*s,17*s,0,red);
    };
    auto paragraph=[&](std::u32string_view s,float x,float& y,float width,float font,float leading) {
        const float gap=.75f;
        const std::u32string_view punctuation=U"，。、！？：；）》”";
        for(size_t start=0;start<s.size();) {
            float used=0; size_t end=start;
            while(end<s.size()) {
                float next=glyphs.at(s[end]).advance*font/100+gap;
                if(used+next>width && end>start) break;
                used+=next; ++end;
            }
            // 避免句读落在下一行开头。
            while(end<s.size() && end>start+1 && punctuation.find(s[end])!=punctuation.npos) --end;
            text(s.substr(start,end-start),x,y,font,gap,light,false);
            start=end; y+=font*leading;
        }
    };
    auto accent=[&](int k){
        return pressed==k ? glm::mix(gold,ivory,flash) : hover==k ? ivory : gold;
    };
    if(!clean && id!=2) {
        seal(41,38,1.14f);
        float x=w*.658f, width=std::min(w*.292f,435.f);
        float y=(h-800)*.5f+108;
        text(d.number,x,y,24,2,gold,false);
        rect(x,y+23,width,1.3f,gold);
        float size=std::min(55.f,(width-6)/float(d.name.size())-3);
        text(d.name,x,y+104,size,3,ivory,false);
        text(d.category,x,y+153,21,2.6f,light,false);
        rect(x,y+187,width,1,gold);
        y+=240;
        float font=std::min(20.f,width/17.8f);
        text(U"文物简介",x,y,23,2,gold,false); y+=42;
        paragraph(d.story,x,y,width,font,1.58f);
        y+=27;
        text(U"鉴赏提示",x,y,23,2,gold,false); y+=42;
        paragraph(d.tip,x,y,width,font,1.58f);
    }
    if(!clean && id==2) {
        float x=w*.044f;
        text(d.name,x,80,46,4,ivory,false);
        seal(x+263,42,.79f);
        text(d.category,x+307,58,21,2,light,false);
        text(U"绢本设色 · 故宫博物院藏",x+307,89,16,1,light,false);
        const auto& t=l.button;
        text(expanded ? U"T  收起介绍" : U"T  作品介绍",t.x+t.w/2,t.y+32,19,1,accent(2));
        if(pressed==2) rect(t.x+18,t.y+48,t.w-36,2,{gold.r,gold.g,gold.b,flash});
        rect(t.x+18,t.y+46,t.w-36,1.3f,accent(2));
        text(d.number,w-x-120,74,25,2,gold,false);
        const auto& b=l.bar;
        if(l.info>0) {
            opacity=glm::smoothstep(.54f,1.f,l.info);
            float col=b.w/3;
            for(int i=0;i<3;i++) {
                float xx=b.x+i*col, yy=b.y-132;
                text(notes[i][0],xx,yy,20,2,gold,false);
                yy+=34;
                paragraph(notes[i][1],xx,yy,col-31,std::min(18.f,(col-31)/16),1.55f);
            }
            opacity=1;
        }
        opacity=full && front && visible.w>.999f ? .49f : 1;
        rect(b.x,b.y,b.w,b.h,ivory,{0,0},{1,1},Preview);
        if(front) {
            float a=b.x+visible.x*b.w,c=b.y+visible.y*b.h;
            float bw=b.w*visible.w,bh=b.h*visible.h;
            glm::vec4 shade(.025,.028,.033,.57);
            rect(b.x,b.y,a-b.x,b.h,shade);
            rect(a+bw,b.y,std::max(0.f,b.x+b.w-a-bw),b.h,shade);
            rect(a,b.y,bw,c-b.y,shade);
            rect(a,c+bh,bw,std::max(0.f,b.y+b.h-c-bh),shade);
            border(a-1,c-1,bw+2,bh+2,1.9f,{.93,.794,.518,1});
        } else {
            rect(b.x,b.y,b.w,b.h,{.035,.04,.05,.73});
            text(U"按 R 恢复正面视角",w/2,b.y+b.h/2+7,21,2,ivory);
        }
    }
    if(!clean) {
        opacity=1;
        float y=h-39;
        auto hint=[&](float x,std::u32string_view key,std::u32string_view action){
            text(key,x,y,18,1,gold,false);
            text(action,x+(key.size()==1?24.f:key==U"Esc"?44.f:49.f),y,18,1,light,false);
        };
        float step=std::min(173.f,(w-198)/6),x=(w-156-step*6)*.5f+12;
        auto mouse=id==2?controls::scroll:controls::object;
        hint(x,U"左键",id==2?U"平移":mouse[0].action);
        hint(x+step,id==2?U"F":U"右键",id==2?(full?U"返回局部":U"查看全卷"):mouse[1].action);
        hint(x+step*2,mouse[2].key,mouse[2].action);
        hint(x+step*3,U"I",U"沉浸欣赏");
        hint(x+step*4,U"F1",U"操作说明");
        hint(x+step*5,U"Esc",U"返回");
        for(int k:{-1,1}) {
            float cx=w-94+33*k;
            text(k<0?U"←":U"→",cx,y+2,30,0,accent(k));
            if(pressed==k) rect(cx-15,y+10,30,2,{gold.r,gold.g,gold.b,flash});
        }
        if(notice>0) {
            opacity=notice;
            float cx=id==2?w/2:w*.324f,cy=id==2?121:62;
            rect(cx-218,cy-29,436,43,{.055,.06,.07,.94});
            text(status,cx,cy,18,1,ivory);
        }
    }
    if(showHelp) helpPanel(w,h,id);
    if(!vertices.empty()) submit(w,h);
}

void MuseumUI::helpPanel(float w,float h,int id) {
    using namespace controls;
    vertices.clear(); opacity=1;
    bool roomMode=id==0, paper=id==2;
    float x=w/2-498,y=h/2-(roomMode?223:312);
    rect(0,0,w,h,{.025,.026,.031,.66});
    rect(x,y,996,roomMode?446:624,{.061,.066,.078,.965});
    text(roomMode?U"展厅漫游":paper?U"长卷鉴赏":U"器物鉴赏",x+48,y+63,30,4,ivory,false);
    text(U"F1  隐藏帮助",x+809,y+60,18,1,light,false);
    rect(x+48,y+90,900,1,gold);
    float xx=x+48,yy=y+135;
    auto title=[&](std::u32string_view t){
        text(t,xx,yy,21,2,ivory,false); yy+=39;
    };
    auto item=[&](Binding b){
        text(b.key,xx,yy,19,1,gold,false);
        text(b.action,xx+150,yy,19,1,light,false); yy+=36;
    };
    auto group=[&](auto& items){for(auto b:items) item(b);};
    title(roomMode?U"基础操作":U"视角控制");
    if(roomMode) group(room);
    else {
        if(paper) group(scroll); else group(object);
        group(view);
        item({U"R",paper?U"恢复正面视角":U"重置视角"});
        yy+=15; title(U"展品切换"); group(change);
    }
    xx+=467; yy=y+135;
    if(roomMode) {title(U"鼠标与退出"); group(capture);}
    else {
        title(U"光照控制"); group(lights);
        yy+=15; title(paper?U"画卷浏览":U"界面操作");
        if(paper) group(browse);
    }
    item(controls::help);
}
