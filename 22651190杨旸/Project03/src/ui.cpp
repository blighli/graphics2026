#include "ui.hpp"
#include <glad/gl.h>
#include <stb_image.h>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <algorithm>

namespace {
const auto assets=std::filesystem::u8path(RESOURCE_ROOT)/"assets/ui";
glm::vec4 tint(unsigned hex,float a=1) {
    return {float(hex>>16)/255,float((hex>>8)&255)/255,float(hex&255)/255,a};
}
const auto ivory=tint(0xEDE6D6),gold=tint(0xB89A65);
}
static unsigned loadUITexture(const char* name,bool rgb) {
    int w,h;
    stbi_set_flip_vertically_on_load(false);
    auto data=stbi_load((assets/name).u8string().c_str(),&w,&h,nullptr,rgb?4:1);
    stbi_set_flip_vertically_on_load(true);
    if(!data) throw std::runtime_error(std::string("缺少文字纹理 ")+name);
    GLint limit=0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE,&limit);
    if(w>limit || h>limit) {
        stbi_image_free(data);
        throw std::runtime_error(std::string(name)+" 超过显卡纹理上限 "+std::to_string(limit));
    }
    GLint old;
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&old);
    GLuint tex;
    glGenTextures(1,&tex);
    glBindTexture(GL_TEXTURE_2D,tex);
    GLint alignment;
    glGetIntegerv(GL_UNPACK_ALIGNMENT,&alignment);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,rgb?GL_RGBA8:GL_R8,w,h,0,rgb?GL_RGBA:GL_RED,GL_UNSIGNED_BYTE,data);
    glPixelStorei(GL_UNPACK_ALIGNMENT,alignment);
    stbi_image_free(data);
    if(std::string_view(name)=="atlas.png") glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,3);
    glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_2D,old);
    if(glGetError()!=GL_NO_ERROR) {
        glDeleteTextures(1,&tex);
        throw std::runtime_error(std::string("UI 纹理上传失败 ")+name);
    }
    return tex;
}
unsigned loadMask(const char* name) {return loadUITexture(name,false);}
MuseumUI::MuseumUI(unsigned shader):program(shader) {
    std::ifstream in(assets/"metrics.txt");
    unsigned code;
    Glyph g;
    const auto message="字形表缺失或损坏 "+(assets/"metrics.txt").u8string();
    while(in>>code) {
        auto i=glyphs.size();
        if(!(in>>g.x>>g.y>>g.advance) || g.x!=float(i%16*144) || g.y!=float(i/16*144)
           || !(g.advance>=0 && g.advance<=144) || !glyphs.emplace(code,g).second)
            throw std::runtime_error(message);
    }
    int width=0,height=0;
    if(!in.eof() || glyphs.empty() || !stbi_info((assets/"atlas.png").u8string().c_str(),&width,&height,nullptr)
       || width!=2304 || height!=int((glyphs.size()+15)/16)*144)
        throw std::runtime_error(message+" 或 atlas.png 与字形表不匹配");
    thumbnail=loadUITexture("scroll.png",true);
    try { atlas=loadMask("atlas.png"); }
    catch(...) { glDeleteTextures(1,&thumbnail); throw; }
    glGenVertexArrays(1,&vao);
    glBindVertexArray(vao);
    glGenBuffers(1,&vbo);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    auto attr=[](int i,int n,size_t off) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,n,GL_FLOAT,GL_FALSE,sizeof(Vertex),reinterpret_cast<void*>(off));
    };
    attr(0,2,offsetof(Vertex,p)); attr(1,2,offsetof(Vertex,uv)); attr(2,4,offsetof(Vertex,color));
    // 类型单独传给 flat 属性，字形边缘的插值 UV 不参与分支判断。
    attr(3,1,offsetof(Vertex,kind));
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER,0);
}
MuseumUI::~MuseumUI() {
    glDeleteBuffers(1,&vbo); glDeleteVertexArrays(1,&vao);
    glDeleteTextures(1,&thumbnail);
    glDeleteTextures(1,&atlas);
}
void MuseumUI::rect(float x,float y,float w,float h,glm::vec4 color,glm::vec2 uv,glm::vec2 span,Kind kind) {
    color.a*=opacity;
    for(int k:{0,1,3,0,3,2}) {
        glm::vec2 corner(k&1,k>>1);
        vertices.push_back({glm::vec2(x,y)+corner*glm::vec2(w,h),uv+span*corner,color,float(kind)});
    }
}
void MuseumUI::border(float x,float y,float w,float h,float t,glm::vec4 c) {
    rect(x,y,w,t,c); rect(x,y+h-t,w,t,c);
    rect(x,y,t,h,c); rect(x+w-t,y,t,h,c);
}
void MuseumUI::text(std::u32string_view str,float x,float y,float size,float gap,glm::vec4 c,bool center) {
    float scale=size/100;
    if(center) {
        float width=-gap;
        for(auto ch:str) width+=glyphs.at(ch).advance*scale+gap;
        x-=width*.5f;
    }
    glm::vec2 atlasSize(2304,144*((glyphs.size()+15)/16));
    for(auto ch:str) {
        const auto& g=glyphs.at(ch);
        if(ch!=U' ') rect(x-16*scale,y-105*scale,136*scale,136*scale,c,
                         glm::vec2(g.x+4,g.y+4)/atlasSize,glm::vec2(136)/atlasSize,GlyphMask);
        x+=g.advance*scale+gap;
    }
}

void MuseumUI::paint(float w,float h,float intro,int id,float fade,bool showHelp) {
    float cx=w/2;
    auto label=[&](std::u32string_view s,float x,float y,float size,float gap,glm::vec4 c,bool center=true){
        text(s,x+1,y+1.5f,size,gap,tint(0x08090B,.86f),center);
        text(s,x,y,size,gap,c,center);
    };
    if(intro>0 && !showHelp) {
        opacity=intro;
        float x=w*.041f,y=31.f;
        label(U"观物",x,y+49,53,19,ivory,false);
        rect(x+141,y+29,25,25,tint(0xA33B32));
        border(x+143,y+31,21,21,.75,tint(0xEDE6D6,.76));
        text(U"观物",x+153.5,y+45,9.7f,0,ivory);
        label(U"GUANWU",x,y+101,15,1.7f,ivory,false);
        label(U"/",x+99,y+101,16,0,gold,false);
        label(U"三维数字博物馆",x+121,y+101,16,2,ivory,false);
        opacity*=1-fade;
        label(held ? U"鼠标左键  继续漫游       F1  操作说明       Esc  退出展厅"
                   : U"W A S D  移动      鼠标  环顾      Tab  鉴赏      F1  操作说明",
              cx,h-53,19,1.5f,ivory);
    }
    if(showHelp) { helpPanel(w,h,0); return; }
    if(id && fade>0) {
        opacity=fade;
        float y=h-(showHelp?225:103);
        const char32_t* names[]={U"",U"青铜镈钟",U"千里江山图",U"青花狮首耳罐"};
        label(names[id],cx,y,31,4,ivory);
        border(cx-83,y+20,36,34,1.4f,gold);
        label(U"E",cx-65,y+44,21,0,ivory);
        label(U"进入鉴赏",cx+29,y+45,21,3,ivory);
        for(float dx:{-157.f,105.f}) rect(cx+dx,y+37,52,1.35f,gold);
    }
}

double MuseumUI::draw(int width,int height,double now,int target) {
    if(held) { alpha=from=0; visible=requested=0; }
    if(target!=requested) {
        requested=target; changed=now; from=alpha;
        if(target) visible=target;
    }
    float t=std::clamp(float((now-changed)/.20),0.f,1.f);
    alpha=glm::mix(from,requested?1.f:0.f,glm::smoothstep(0.f,1.f,t));
    float age=float(now-started);
    float intro=held ? 1.f : glm::smoothstep(0.f,.6f,age)*(1-glm::smoothstep(5.6f,6.35f,age));
    vertices.clear();
    // 以帧缓冲短边限制缩放，超宽或竖屏时始终保留安全边距。
    float scale=std::min(width/1060.f,height/800.f);
    float w=width/scale,h=height/scale;
    paint(w,h,intro,visible,held?0:alpha,help);
    if(!vertices.empty()) submit(w,h);
    if(held || help) return -1;
    if(t<1 || (!help && (age<.6f || (age>=5.6f && age<6.35f)))) return 0;
    if(!help && age<5.6f) return 5.6-age;
    return -1;
}

void MuseumUI::submit(float w,float h) {
    // 仅保存本次覆盖的状态，包括独立的 RGB/Alpha 混合因子。
    GLint oldProgram,oldVAO,buffer,unit,tex,src,dst,srcA,dstA;
    glGetIntegerv(GL_CURRENT_PROGRAM,&oldProgram);
    glGetIntegerv(GL_VERTEX_ARRAY_BINDING,&oldVAO);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING,&buffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE,&unit);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&tex);
    glGetIntegerv(GL_BLEND_SRC_RGB,&src); glGetIntegerv(GL_BLEND_DST_RGB,&dst);
    glGetIntegerv(GL_BLEND_SRC_ALPHA,&srcA); glGetIntegerv(GL_BLEND_DST_ALPHA,&dstA);
    bool depth=glIsEnabled(GL_DEPTH_TEST),blend=glIsEnabled(GL_BLEND);
    glDisable(GL_DEPTH_TEST); glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    glUseProgram(program);
    glUniform2f(glGetUniformLocation(program,"viewport"),w,h);
    GLint oldThumb;
    glActiveTexture(GL_TEXTURE4);
    glGetIntegerv(GL_TEXTURE_BINDING_2D,&oldThumb);
    glBindTexture(GL_TEXTURE_2D,thumbnail);
    glUniform1i(glGetUniformLocation(program,"thumbnail"),4);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,atlas);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(Vertex),vertices.data(),GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES,0,GLsizei(vertices.size()));
    glBindVertexArray(oldVAO); glBindBuffer(GL_ARRAY_BUFFER,buffer);
    glUseProgram(oldProgram);
    glBindTexture(GL_TEXTURE_2D,tex);
    glActiveTexture(GL_TEXTURE4); glBindTexture(GL_TEXTURE_2D,oldThumb);
    glActiveTexture(unit);
    glBlendFuncSeparate(src,dst,srcA,dstA);
    if(depth) glEnable(GL_DEPTH_TEST);
    if(!blend) glDisable(GL_BLEND);
}
