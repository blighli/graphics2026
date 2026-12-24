// 仅用于离线生成资源，运行程序不链接 CoreText。
// clang++ -std=c++17 tools/bake_ui.cpp -framework CoreText -framework CoreGraphics -framework CoreFoundation -framework ImageIO -o build/bake_ui
#include <CoreText/CoreText.h>
#include <ImageIO/ImageIO.h>
#include <cstring>
#include <fstream>
#include <set>
#include <iostream>
#include <string>
#include <stdexcept>

CGContextRef canvas(int w,int h) {
    auto space=CGColorSpaceCreateDeviceGray();
    auto c=CGBitmapContextCreate(nullptr,w,h,8,w,space,kCGImageAlphaNone);
    CGColorSpaceRelease(space);
    CGContextSetGrayFillColor(c,1,1);
    return c;
}
void save(CGContextRef c,const char* path) {
    auto url=CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)path,strlen(path),false);
    auto out=CGImageDestinationCreateWithURL(url,CFSTR("public.png"),1,nullptr);
    auto img=CGBitmapContextCreateImage(c);
    CGImageDestinationAddImage(out,img,nullptr);
    if(!CGImageDestinationFinalize(out)) throw std::runtime_error(path);
    CFRelease(out); CFRelease(url); CGImageRelease(img); CGContextRelease(c);
}
CTFontRef primary,extra=nullptr;
CTFontRef loadFont(const char* name) {
    auto provider=CGDataProviderCreateWithFilename(name);
    if(!provider) throw std::runtime_error(name);
    auto cg=CGFontCreateWithDataProvider(provider);
    CGDataProviderRelease(provider);
    if(!cg) throw std::runtime_error(name);
    auto f=CTFontCreateWithGraphicsFont(cg,100,nullptr,nullptr);
    CGFontRelease(cg);
    return f;
}
double glyph(CGContextRef c,char16_t ch,double x,double y,double size) {
    UniChar u=ch; CGGlyph g;
    auto font=primary;
    if(!CTFontGetGlyphsForCharacters(font,&u,&g,1)) {
        font=extra;
        if(!font || !CTFontGetGlyphsForCharacters(font,&u,&g,1))
            throw std::runtime_error("missing "+std::to_string(ch));
    }
    CGSize advance;
    CTFontGetAdvancesForGlyphs(font,kCTFontOrientationHorizontal,&g,&advance,1);
    double scale=size/100;
    CGAffineTransform t={scale,0,0,scale,x,y};
    auto path=CTFontCreatePathForGlyph(font,g,&t);
    if(path) {
        CGContextAddPath(c,path);
        CGContextFillPath(c);
        CGPathRelease(path);
    }
    return advance.width*scale;
}
int main(int argc,char**argv) {
    if(argc<2 || argc>3) return 1;
    primary=loadFont(argv[1]);
    if(argc==3) extra=loadFont(argv[2]);
    std::string line;
    std::ifstream input("assets/ui/characters.txt");
    if(!getline(input,line) || line.empty()) throw std::runtime_error("无法读取 assets/ui/characters.txt");
    auto str=CFStringCreateWithCString(nullptr,line.c_str(),kCFStringEncodingUTF8);
    if(!str) throw std::runtime_error("characters.txt 需要 UTF-8 编码");
    std::u16string chars;
    for(CFIndex n=0;n<CFStringGetLength(str);++n)
        chars+=char16_t(CFStringGetCharacterAtIndex(str,n));
    CFRelease(str);
    for(int i=32;i<=126;i++) chars+=char16_t(i);
    std::set<char16_t> codes(chars.begin(),chars.end());
    int rows=(codes.size()+15)/16, i=0;
    auto atlas=canvas(2304,rows*144);
    std::ofstream metrics("assets/ui/metrics.txt");
    for(auto ch:codes) {
        int x=i%16*144,y=i/16*144;
        CGContextSaveGState(atlas);
        CGContextClipToRect(atlas,CGRectMake(x,rows*144-y-144,144,144));
        auto adv=glyph(atlas,ch,x+20,rows*144-y-109,100);
        CGContextRestoreGState(atlas);
        metrics<<int(ch)<<" "<<x<<" "<<y<<" "<<adv<<"\n";
        ++i;
    }
    // 留出至少四像素透明边界，保证缩小过滤时不采到邻格。
    auto bytes=static_cast<unsigned char*>(CGBitmapContextGetData(atlas));
    for(int y=0;y<rows*144;y++) for(int x=0;x<2304;x++)
        if((x%144<4 || x%144>=140 || y%144<4 || y%144>=140) && bytes[y*2304+x])
            throw std::runtime_error("atlas guard band");
    if(!metrics.flush()) throw std::runtime_error("无法写入 assets/ui/metrics.txt");
    save(atlas,"assets/ui/atlas.png");
    std::cout<<i<<" glyphs\n";
    auto plaques=canvas(1536,3*864);
    auto text=[&](int row,std::u16string s,double size,double tracking,double baseline) {
        double width=0;
        for(auto ch:s) width+=glyph(plaques,ch,-200,-200,size)+tracking;
        double x=(1536-width+tracking)*.5;
        for(auto ch:s) x+=glyph(plaques,ch,x,(2-row)*864+baseline,size)+tracking;
    };
    const std::u16string titles[]={u"青铜镈钟",u"千里江山图（局部）",u"青花狮首耳罐"};
    const std::u16string subs[]={u"青铜器 · 乐器",u"北宋 · 王希孟",u"元代 · 瓷器"};
    for(int row=0;row<3;row++) {
        text(row,titles[row],row==1?144:row==2?203:232,row==1?0:10,475);
        text(row,subs[row],row==1?114:139,8,157);
        CGContextFillRect(plaques,CGRectMake(166,(2-row)*864+375,1204,5));
    }
    save(plaques,"assets/ui/plaques.png");
    CFRelease(primary);
    if(extra) CFRelease(extra);
}
