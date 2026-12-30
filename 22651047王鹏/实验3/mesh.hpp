#pragma once
#include "program.hpp"
#include <map>
#include <sstream>
#include <iostream>
#include <unordered_map>
struct Vertex {
    Vec3 p, n, color;
    float kind = 0;
};
using Geometry = std::vector<Vertex>;
struct Mesh {
    GLuint vao = 0, vbo = 0;
    GLsizei count = 0;
    explicit Mesh(const Geometry &data) : count(static_cast<GLsizei>(data.size())) {
        using namespace glapi;
        GenVertexArrays(1, &vao);
        BindVertexArray(vao);
        GenBuffers(1, &vbo);
        BindBuffer(GL_ARRAY_BUFFER, vbo);
        BufferData(GL_ARRAY_BUFFER, data.size() * sizeof(Vertex), data.data(), GL_STATIC_DRAW);
        for (int i = 0; i < 4; i++) {
            EnableVertexAttribArray(i);
            VertexAttribPointer(i, i == 3 ? 1 : 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                                reinterpret_cast<void *>(i * 3 * sizeof(float)));
        }
    }
    Mesh(const Mesh &) = delete;
    ~Mesh() {
        glapi::DeleteBuffers(1, &vbo);
        glapi::DeleteVertexArrays(1, &vao);
    }
    void draw() const {
        glapi::BindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, count);
    }
};
struct Material {
    Vec3 color{.8, .78, .72};
    float emission = 0;
};
using Materials = std::unordered_map<std::string, Material>;
inline Vec3 readVec(std::istream &s) {
    Vec3 v;
    if (!(s >> v.x >> v.y >> v.z))
        throw std::runtime_error("Invalid vector");
    return v;
}
inline void readMtl(fs::path file, Materials &mats) {
    std::ifstream in(file);
    if (!in)
        throw std::runtime_error("Missing material library: " + file.string());
    std::string line, name, op;
    while (getline(in, line)) {
        std::istringstream row(line);
        if (!(row >> op))
            continue;
        if (op == "newmtl")
            row >> name;
        if (op == "Kd")
            mats[name].color = readVec(row);
        if (op == "Ke") {
            Vec3 e = readVec(row);
            mats[name].emission = dot(e, e) > 0 ? 1 : 0;
        }
    }
}
// 正索引从 1 开始，负索引相对于当前顶点表末尾。
inline size_t objIndex(std::string s, size_t count) {
    size_t used = 0;
    long i = std::stol(s, &used);
    if (i == 0 || used != s.size() || i > long(count) || i < -long(count))
        throw std::runtime_error("Invalid OBJ index: " + s);
    return i < 0 ? count + i : i - 1;
}
inline std::map<std::string, Geometry> loadObj(const fs::path &path) {
    std::ifstream in(path);
    if (!in)
        throw std::runtime_error("Cannot open " + path.string());
    std::vector<Vec3> coords, normals;
    Materials mats;
    std::map<std::string, Geometry> parts;
    std::string line, op, name = "model", material;
    size_t lineNumber = 0;
    try {
        while (getline(in, line)) {
            ++lineNumber;
            std::istringstream row(line);
            if (!(row >> op))
                continue;
            if (op == "mtllib") {
                std::string file;
                while (row >> file && file[0] != '#')
                    readMtl(path.parent_path() / file, mats);
            } else if (op == "usemtl")
                row >> material;
            else if (op == "o")
                row >> name;
            else if (op == "v")
                coords.push_back(readVec(row));
            else if (op == "vn")
                normals.push_back(unit(readVec(row)));
            else if (op == "f") {
                const auto &m = mats[material];
                std::vector<Vertex> face;
                std::string token;
                while (row >> token && token[0] != '#') {
                    auto a = token.find('/'), b = token.rfind('/');
                    Vec3 p = coords.at(objIndex(token.substr(0, a), coords.size())), n{};
                    if (a != b && b + 1 < token.size())
                        n = normals.at(objIndex(token.substr(b + 1), normals.size()));
                    face.push_back({p, n, m.color, m.emission});
                }
                if (face.size() < 3)
                    throw std::runtime_error("Face has fewer than three vertices");
                auto &out = parts[name];
                for (size_t k = 2; k < face.size(); ++k) {
                    Vec3 normal = unit(cross(face[k - 1].p - face[0].p, face[k].p - face[0].p));
                    if (dot(normal, normal) < .5f)
                        continue;
                    for (auto v : {face[0], face[k - 1], face[k]}) {
                        if (dot(v.n, v.n) < .01f)
                            v.n = normal;
                        out.push_back(v);
                    }
                }
            }
        }
    } catch (std::exception &e) {
        throw std::runtime_error(path.string() + " line " + std::to_string(lineNumber) + ": " + e.what());
    }
    size_t triangles = 0;
    for (auto &part : parts)
        triangles += part.second.size() / 3;
    if (!triangles)
        throw std::runtime_error("Empty model: " + path.string());
    std::cout << coords.size() << " vertices, " << triangles << " triangles, " << parts.size()
              << " objects\n";
    return parts;
}
