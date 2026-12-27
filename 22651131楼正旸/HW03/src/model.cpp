#include "model.hpp"
#include <charconv>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace {
using Materials=std::unordered_map<std::string,Material>;

Vec readVec(std::istream& row) {
    Vec v;
    if(!(row>>v.x>>v.y>>v.z) || !std::isfinite(dot(v,v)))
        throw std::runtime_error("三维向量无效");
    return v;
}
void readMtl(const std::filesystem::path& file, Materials& materials) {
    std::ifstream in(file);
    if(!in) throw std::runtime_error("无法打开材质文件 "+file.string());
    Material* m=nullptr;
    std::string line,tag,name;
    while(std::getline(in,line)) {
        std::istringstream row(line);
        if(!(row>>tag)) continue;
        if(tag=="newmtl" && row>>name) m=&materials[name];
        else if(m) {
            if(tag=="Kd") m->kd=readVec(row);
            if(tag=="Ks") m->specular=readVec(row);
            if(tag=="Ke") m->emission=readVec(row);
            if(tag=="Ns" && !(row>>m->power)) throw std::runtime_error("高光指数无效");
        }
    }
}

// OBJ 正索引从 1 开始，负索引相对于该行之前已读入的元素计数。
int indexOf(const std::string& field,int size) {
    int i=0;
    auto end=field.data()+field.size();
    auto result=std::from_chars(field.data(),end,i);
    if(result.ec!=std::errc{} || result.ptr!=end || i==0 || i>size || i < -size)
        throw std::runtime_error("OBJ 索引无效 "+field);
    return i>0?i-1:size+i;
}
struct Corner { int v, n; };
Corner parseCorner(const std::string& token,int nv,int nn) {
    auto first=token.find('/'), last=token.rfind('/');
    // 支持 v、v/vt、v//vn、v/vt/vn，此工程使用材质色，不采样纹理。
    int n=first!=last && last+1<token.size()?indexOf(token.substr(last+1),nn):-1;
    return {indexOf(token.substr(0,first),nv),n};
}
}
Model readObj(const std::filesystem::path& file) {
    std::ifstream in(file);
    if(!in) throw std::runtime_error("无法打开模型 "+file.string());
    std::vector<Vec> positions,normals;
    std::vector<Corner> polygon;
    Materials materials;
    Material current;
    std::string line,tag,word;
    Model model;
    int lineNumber=0;
    try {
        while(std::getline(in,line)) {
            ++lineNumber;
            std::istringstream row(line.substr(0,line.find('#')));
            if(!(row>>tag)) continue;
            if(tag=="v") positions.push_back(readVec(row));
            else if(tag=="vn") normals.push_back(unit(readVec(row)));
            else if(tag=="mtllib") {
                while(row>>word) readMtl(file.parent_path()/word,materials);
            } else if(tag=="usemtl") {
                if(!(row>>word) || !materials.count(word))
                    throw std::runtime_error("未定义材质 "+word);
                current=materials.at(word);
            } else if(tag=="f") {
                polygon.clear();
                while(row>>word) polygon.push_back(parseCorner(word,int(positions.size()),int(normals.size())));
                if(polygon.size()<3) throw std::runtime_error("面至少需要三个顶点");
                ++model.faces;
                // 以首顶点为扇心，将凸多边形转成三角形。缺少 vn 时计算面法线。
                for(size_t i=2;i<polygon.size();++i) {
                    Corner a=polygon.front(), b=polygon[i-1], c=polygon[i];
                    Vec n=cross(positions[b.v]-positions[a.v],positions[c.v]-positions[a.v]);
                    if(length(n)<1e-15f) continue;
                    n=unit(n);
                    for(Corner corner:{a,b,c}) {
                        Vec normal=corner.n>=0?normals[corner.n]:n;
                        if(length(normal)==0) normal=n;
                        model.triangles.push_back({positions[corner.v],normal,current});
                    }
                }
            }
        }
    } catch(const std::exception& e) {
        throw std::runtime_error(file.string()+" ("+std::to_string(lineNumber)+") "+e.what());
    }
    if(model.triangles.empty()) throw std::runtime_error("模型没有可绘制的三角形");
    model.positions=int(positions.size());
    Vec lo=model.triangles[0].position,hi=lo;
    for(const auto& v:model.triangles) {
        auto p=v.position;
        lo={std::min(lo.x,p.x),std::min(lo.y,p.y),std::min(lo.z,p.z)};
        hi={std::max(hi.x,p.x),std::max(hi.y,p.y),std::max(hi.z,p.z)};
    }
    model.center=(lo+hi)*.5f;
    for(const auto& v:model.triangles)
        model.radius=std::max(model.radius,length(v.position-model.center));
    return model;
}
