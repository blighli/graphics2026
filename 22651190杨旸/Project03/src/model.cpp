#include <iostream>
#include "model.hpp"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {
// OBJ 和 MTL 共用逐行读取逻辑，错误定位到源文件行号。
template<class F>
void parse(const fs::path& file, F handle) {
    std::ifstream input(file);
    if (!input) throw std::runtime_error("无法打开 " + file.u8string());
    std::string line, key;
    int number = 0;
    while (std::getline(input, line)) {
        ++number;
        std::istringstream row(line.substr(0, line.find('#')));
        if (!(row >> key)) continue;
        try {
            handle(key, row);
        } catch (const std::exception& e) {
            throw std::runtime_error(file.u8string() + ":" + std::to_string(number) + " " + e.what());
        }
    }
    if (input.bad()) throw std::runtime_error("读取失败 " + file.u8string());
}

template<class... T>
void read(std::istream& row, T&... values) {
    if (!(row >> ... >> values)) throw std::runtime_error("字段缺失或格式错误");
}

void loadMaterials(Model& model, const fs::path& file) {
    Material* current = nullptr;
    parse(file, [&](const std::string& key, std::istream& row) {
        std::string name;
        if (key == "newmtl") {
            read(row, name);
            current = &model.parts[name];
        } else if (current) {
            auto& m = *current;
            if (key == "Kd") read(row, m.kd.x, m.kd.y, m.kd.z);
            if (key == "Ks") read(row, m.ks.x, m.ks.y, m.ks.z);
            if (key == "Ns") read(row, m.ns);
            if (key == "map_Kd") {
                read(row, name);
                m.texture = file.parent_path() / fs::u8path(name);
                if (!fs::is_regular_file(m.texture)) throw std::runtime_error("缺少纹理 " + name);
            }
        }
    });
}

template<class T>
T lookup(const std::vector<T>& data, const std::string& token) {
    size_t end;
    int i = std::stoi(token, &end);
    if (end != token.size() || !i) throw std::runtime_error("非法索引 " + token);
    // 正索引从 1 起算，负索引从当前数组末尾回溯。
    auto offset=i>0 ? size_t(i) : size_t(-static_cast<long long>(i));
    if(offset>data.size()) throw std::runtime_error("索引越界 "+token);
    return data[i>0 ? offset-1 : data.size()-offset];
}
}

Model loadModel(const fs::path& file) {
    Model model;
    std::vector<glm::vec3> positions, normals;
    std::vector<glm::vec2> uv;
    std::vector<Vertex> face;
    std::string active;
    size_t triangles = 0;
    parse(file, [&](const std::string& key, std::istream& row) {
        std::string token;
        if (key == "mtllib") {
            read(row, token);
            loadMaterials(model, file.parent_path() / fs::u8path(token));
        } else if (key == "usemtl") {
            read(row, active);
            if (!model.parts.count(active)) throw std::runtime_error("未知材质 " + active);
        } else if (key == "v" || key == "vn") {
            glm::vec3 v;
            read(row, v.x, v.y, v.z);
            if (key == "vn") normals.push_back(v);
            else {
                positions.push_back(v);
                model.low = glm::min(model.low, v);
                model.high = glm::max(model.high, v);
            }
        } else if (key == "vt") {
            glm::vec2 t;
            read(row, t.x, t.y);
            uv.push_back(t);
        } else if (key == "f") {
            face.clear();
            while (row >> token) {
                auto a = token.find('/'), b = token.rfind('/');
                Vertex v{lookup(positions, token.substr(0,a)), glm::vec3(0), glm::vec2(0)};
                if (a != std::string::npos) {
                    auto end = a == b ? token.size() : b;
                    if (end > a+1) v.uv = lookup(uv, token.substr(a+1,end-a-1));
                    if (b != a && b+1 < token.size()) v.normal = lookup(normals,token.substr(b+1));
                }
                face.push_back(v);
            }
            if (face.size() < 3) throw std::runtime_error("面顶点不足");
            // 按材质合并绘制，凸多边形拆为三角扇。
            auto& out = model.parts[active].vertices;
            for (size_t i = 2; i < face.size(); ++i) {
                // 仅为缺失法线的顶点补面法线，保留扫描模型原始法线。
                auto cross = glm::cross(face[i-1].position-face[0].position,
                                        face[i].position-face[0].position);
                for (auto v : {face[0], face[i-1], face[i]}) {
                    if (glm::dot(v.normal,v.normal) == 0)
                        v.normal = glm::length(cross)>0 ? glm::normalize(cross) : glm::vec3(0,1,0);
                    out.push_back(v);
                }
                ++triangles;
            }
        }
    });
    if (!triangles || glm::length(model.high - model.low) <= 0)
        throw std::runtime_error("无有效几何 " + file.u8string());
    std::cout << file.filename() << " OK vertices=" << positions.size()
              << " triangles=" << triangles << " materials=" << model.parts.size()
              << " bounds=[" << model.low.x << "," << model.low.y << "," << model.low.z
              << "]..[" << model.high.x << "," << model.high.y << "," << model.high.z << "]\n";
    return model;
}
