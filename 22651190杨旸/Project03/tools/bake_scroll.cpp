// 在工程根目录编译运行：c++ -O2 -std=c++17 -Ithird_party/stb tools/bake_scroll.cpp -o build/bake_scroll
// 输出 24 位 TGA，可用 sips -s format png build/scroll.tga --out assets/ui/scroll.png 转为 PNG。
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#include <stb_image.h>
#include <fstream>
#include <memory>
#include <vector>
#include <string>
#include <stdexcept>
#include <cmath>
#include <iostream>
int main(){
    constexpr int width=2498,height=100;
    std::vector<unsigned> sums(width*height*3),counts(width*height);
    std::ifstream obj("assets/models/Jiangshan/Complete.obj");
    std::string token;
    int offset=0;
    for(int i=0;i<10;i++){
        std::string name="silk0"+std::to_string(i);
        while(obj>>token && token!="Silk0"+std::to_string(i)) {}
        while(obj>>token && token!="vt") {}
        float u;
        if(!(obj>>u)) throw std::runtime_error(name);
        int w,h;
        std::unique_ptr<unsigned char,decltype(&stbi_image_free)> pixels(stbi_load(("assets/models/Jiangshan/"+name+".jpg").c_str(),&w,&h,nullptr,3),stbi_image_free);
        auto data=pixels.get();
        if(!data || h!=1600) throw std::runtime_error(name);
        int trim=std::lround(u*w);
        if(trim!=16) throw std::runtime_error("UV mismatch");
        for(int y=0;y<h;y++) for(int x=trim;x<w-trim;x++){
            int dest=(y/16)*width+(offset+x-trim)*width/39974;
            counts.at(dest)++;
            for(int c=0;c<3;c++) sums[dest*3+c]+=data[(y*w+x)*3+2-c];
        }
        offset+=w-2*trim;
    }
    if(offset!=39974) throw std::runtime_error("width mismatch");
    std::ofstream out("build/scroll.tga",std::ios::binary);
    unsigned char hdr[18]={0,0,2};
    hdr[12]=width%256; hdr[13]=width/256; hdr[14]=height; hdr[16]=24; hdr[17]=32;
    out.write((char*)hdr,18);
    for(size_t i=0;i<sums.size();i++) out.put(char(sums[i]/counts[i/3]));
    if(!out) throw std::runtime_error("无法写入 build/scroll.tga");
    std::cout<<offset<<" x 1600 -> "<<width<<" x "<<height<<'\n';
}
