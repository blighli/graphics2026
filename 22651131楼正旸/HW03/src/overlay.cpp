// macOS 的中文叠加层。文字排版和缓存与模型、相机及照明分离。
#include "render.hpp"
#include <CoreText/CoreText.h>
#include <vector>

namespace {
struct Canvas {
    CGContextRef ctx;
    int height;
    void ink(unsigned rgb,float a=1) {
        CGContextSetRGBFillColor(ctx,(rgb>>16)/255.,((rgb>>8)&255)/255.,(rgb&255)/255.,a);
    }
    void text(int x,int y,const std::string& str,int size,unsigned rgb,bool bold=false) {
        auto font=CTFontCreateWithName(bold?CFSTR("PingFangSC-Semibold"):CFSTR("PingFangSC-Regular"),size,nullptr);
        const void* keys[]={kCTFontAttributeName,kCTForegroundColorFromContextAttributeName};
        const void* vals[]={font,kCFBooleanTrue};
        auto attr=CFDictionaryCreate(nullptr,keys,vals,2,nullptr,nullptr);
        auto label=CFStringCreateWithCString(nullptr,str.c_str(),kCFStringEncodingUTF8);
        auto s=CFAttributedStringCreate(nullptr,label,attr);
        auto line=CTLineCreateWithAttributedString(s);
        ink(rgb);
        CGContextSetTextPosition(ctx,x,height-y);
        CTLineDraw(line,ctx);
        CFRelease(line); CFRelease(s); CFRelease(label); CFRelease(attr); CFRelease(font);
    }
    void paint(int w,const Options& o,bool fly,bool custom,int count) {
        const int gold=0xffd89b, white=0xf7f9ff, dim=0xcddcf3;
        CGContextSetRGBStrokeColor(ctx,1,.83,.56,1);
        CGContextSetLineWidth(ctx,1.2);
        CGContextStrokeEllipseInRect(ctx,CGRectMake(29,height-59,32,32));
        ink(gold);
        CGPoint star[]={{45,22},{48,40},{64,43},{48,46},{45,64},{42,46},{26,43},{42,40}};
        CGContextBeginPath(ctx);
        CGContextMoveToPoint(ctx,45,height-22);
        for(auto p:star) CGContextAddLineToPoint(ctx,p.x,height-p.y);
        CGContextClosePath(ctx);
        CGContextFillPath(ctx);
        text(77,43,custom?"三维模型浏览":"星穹天文台",21,white,true);
        text(78,62,custom?"W A V E F R O N T    /    O B J":"S U M M I T    O B S E R V A T O R Y",9,gold,true);
        if(w>630) {
            const char* names[]={"1   主光","2   轮廓光","3   暖灯"};
            bool lit[]={o.key,o.rim,o.lamps};
            unsigned tones[]={0xffda93,0x89deff,0xff9059};
            for(int i=0;i<3;i++) {
                int x=w-300+95*i;
                ink(lit[i]?tones[i]:0x6c7890);
                CGContextFillEllipseInRect(ctx,CGRectMake(x,height-46,7,7));
                text(x+15,48,names[i],13,lit[i]?white:0x8794a8);
            }
            if(!o.shadow || o.wire) text(w-151,72,o.wire?"V   线框模式":"J   已关闭阴影",12,gold);
        }
        text(28,height-29,fly?"自由漫游":"环绕观察",16,gold,true);
        if(w>360) text(117,height-29,"Tab  切换",13,white);
        if(w>730) text(218,height-29,fly?"左拖转向      WASD 移动      Q / E 升降":"左拖旋转      右拖平移      滚轮缩放",13,white);
        if(w>1120) text(530,height-29,custom?"O  返回天文台     V  线框":"Z 全景     X 入口     C 厅内     B 镜筒",13,dim);
        if(w>640) text(w-176,height-29,"R 复位      H 隐藏界面",13,dim);
        if(w>1210) text(w-324,height-29,std::to_string(count)+"  个三角形",12,dim);
    }
};
}

void Overlay::draw(int w,int h,const Options& o,bool fly,bool custom,int triangles) {
    std::string signature=std::to_string(w)+"x"+std::to_string(h);
    for(bool b:{o.key,o.rim,o.lamps,o.shadow,o.wire,fly}) signature+=b?'1':'0';
    glBindTexture(GL_TEXTURE_2D,texture);
    if(signature!=cached) {
        std::vector<unsigned> pixels(size_t(2*w)*2*h);
        auto rgb=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto ctx=CGBitmapContextCreate(pixels.data(),2*w,2*h,8,w*8,rgb,kCGImageAlphaPremultipliedLast);
        CGColorSpaceRelease(rgb);
        if(!ctx) return;
        CGContextScaleCTM(ctx,2,2);
        Canvas{ctx,h}.paint(w,o,fly,custom,triangles);
        CGContextRelease(ctx);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,2*w,2*h,0,GL_RGBA,GL_UNSIGNED_BYTE,pixels.data());
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        cached=signature;
    }
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    label.use();
    glUniform1f(label.at("height"),float(h));
    glDrawArrays(GL_TRIANGLES,0,3);
    glDisable(GL_BLEND);
}
