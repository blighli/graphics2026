#pragma once
#include <glm/glm.hpp>
#include <map>
#include "navigation.hpp"
#include <string>
#include <string_view>
#include <vector>

unsigned loadMask(const char* name);
class MuseumUI {
    struct Vertex { glm::vec2 p,uv; glm::vec4 color; float kind; };
    struct Glyph { float x,y,advance; };
    std::map<char32_t,Glyph> glyphs;
    std::vector<Vertex> vertices;
    unsigned program,vao=0,vbo=0,atlas=0,thumbnail=0;
    float opacity=1;
    double started=0,changed=0;
    int visible=0,requested=0;
    float from=0,alpha=0;
    enum Kind { GlyphMask, Solid, Preview, Background };
    void helpPanel(float w,float h,int id);
    void rect(float x,float y,float w,float h,glm::vec4 color,glm::vec2 uv={0,0},glm::vec2 span={0,0},Kind kind=Solid);
    void border(float x,float y,float w,float h,float thickness,glm::vec4 color);
    void text(std::u32string_view,float x,float baseline,float size,float spacing,glm::vec4,bool center=true);
    void paint(float width,float height,float intro,int id,float fade,bool help);
    void submit(float width,float height);
public:
    explicit MuseumUI(unsigned shader);
    MuseumUI(const MuseumUI&)=delete;
    MuseumUI& operator=(const MuseumUI&)=delete;
    ~MuseumUI();
    void background(const Layout&,bool scroll,bool clean);
    void inspect(const Layout&,int id,bool full,bool clean,bool showHelp,bool front,Rect visible);
    bool help=false,held=false;
    int hover=0,pressed=0;
    float flash=0,notice=0;
    std::u32string status;
    bool expanded=true;
    void start(double now){started=now;}
    // 返回下次重绘前的等待秒数，负值表示只等输入。
    double draw(int width,int height,double now,int target);
};
