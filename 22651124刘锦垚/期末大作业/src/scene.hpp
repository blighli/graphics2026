#pragma once
#include "mesh.hpp"
#include "dispatch.hpp"
#include "model.hpp"
#include <map>

namespace land {
float shore(float x,float z);
float height(float x,float z);
void build(Mesh&,const Rail&);
void towns(Mesh&,const Rail&);
void track(Mesh&,const Rail&);
}
namespace stock {
void car(Mesh&);
void wheel(Mesh&);
void door(Mesh&);
void props(std::map<std::string,Mesh>&);
}

// 静态几何按地块合并，运动部件单独保留局部坐标。整场只上传一次静态 VBO。
struct Scene {
    std::vector<Point> data;
    std::vector<Shape> chunks,engine;
    std::map<std::string,Shape> moving;
    Scene(const fs::path& assets,const Rail& rail);
    std::vector<Instance> instances(const Dispatch& game) const;
private:
    Shape store(const std::string& name,const std::vector<Point>& points);
};
Mat4 locomotive(const Dispatch& g);
Mat4 carriage(const Dispatch& g);
Vec3 letterPosition(const Dispatch& game);
