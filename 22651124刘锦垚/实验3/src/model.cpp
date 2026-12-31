#include "model.hpp"
#include <charconv>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <unordered_map>

std::string readText(const fs::path& file) {
    std::ifstream f(file, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot open " + file.u8string());
    return {std::istreambuf_iterator<char>(f), {}};
}

namespace {
using Lookup = std::unordered_map<std::string, size_t>;

std::string tail(std::istringstream& line) {
    std::string text;
    std::getline(line >> std::ws, text);
    text.erase(text.find_last_not_of(" \r\t") + 1);
    return text;
}

Vec3 readVec(std::istringstream& line) {
    Vec3 v;
    if (!(line >> v.x >> v.y >> v.z) || !std::isfinite(dot(v,v)))
        throw std::runtime_error("expected three finite coordinates");
    return v;
}

size_t material(Model& model, Lookup& ids, const std::string& name) {
    auto [it, fresh] = ids.emplace(name, model.materials.size());
    if (fresh) model.materials.push_back({name});
    return it->second;
}

void readMtl(const fs::path& file, Model& model, Lookup& ids) {
    std::ifstream input(file);
    if (!input) {
        std::cerr << "Missing material library " << file.u8string() << ", using default colors\n";
        return;
    }
    Material* mat = nullptr;
    std::string line, tag;
    while (std::getline(input, line)) {
        std::istringstream in(line.substr(0, line.find('#')));
        if (!(in >> tag)) continue;
        if (tag == "newmtl") {
            auto id = material(model, ids, tail(in));
            mat = &model.materials[id];
        } else if (mat) {
            if (tag == "Kd") mat->diffuse = readVec(in);
            if (tag == "Ks") mat->specular = readVec(in);
            if (tag == "Ke") mat->emission = readVec(in);
            if (tag == "Ns") {
                float gloss;
                if (in >> gloss) mat->gloss = std::clamp(gloss, 1.f, 1024.f);
            }
        }
    }
}

// OBJ 的正索引从 1 开始，负索引相对于当前数组末尾，0 非法。
int resolve(std::string_view text, size_t size) {
    int index = 0;
    auto end = text.data()+text.size();
    auto [ptr, err] = std::from_chars(text.data(), end, index);
    if (err != std::errc() || ptr != end || !index)
        throw std::runtime_error("invalid OBJ index");
    auto pos = index > 0 ? index-1 : static_cast<long long>(size)+index;
    if (pos < 0 || pos >= static_cast<long long>(size))
        throw std::runtime_error("OBJ index out of range");
    return static_cast<int>(pos);
}

struct Corner { int p, n = -1; };
Corner corner(std::string_view token, size_t nv, size_t nt, size_t nn) {
    auto slash = token.find('/');
    Corner c{resolve(token.substr(0, slash), nv)};
    if (slash == token.npos) return c;
    token.remove_prefix(slash+1);
    slash = token.find('/');
    // 此实验使用 MTL 颜色，检查纹理坐标索引，但不需要在 GPU 上采样贴图。
    if (slash != 0) resolve(token.substr(0, slash), nt);
    if (slash != token.npos) c.n = resolve(token.substr(slash+1), nn);
    return c;
}
} // namespace

Model loadObj(const fs::path& file) {
    std::ifstream input(file);
    if (!input) throw std::runtime_error("Cannot open " + file.u8string());
    Model model;
    Lookup ids;
    std::string text, tag, group = "default", surface = "default";
    std::vector<Vec3> points, normals;
    std::vector<Corner> poly;
    size_t uvCount = 0, lineNumber = 0;

    try {
        while (std::getline(input, text)) {
            ++lineNumber;
            if (lineNumber == 1 && text.compare(0,3,"\xef\xbb\xbf") == 0) text.erase(0,3);
            std::istringstream in(text.substr(0, text.find('#')));
            if (!(in >> tag)) continue;
            if (tag == "v") points.push_back(readVec(in));
            else if (tag == "vn") normals.push_back(unit(readVec(in)));
            else if (tag == "vt") ++uvCount;
            else if (tag == "mtllib") readMtl(file.parent_path() / fs::u8path(tail(in)), model, ids);
            else if (tag == "usemtl") surface = tail(in);
            else if (tag == "o" || tag == "g") group = tail(in);
            else if (tag == "f") {
                poly.clear();
                std::string token;
                while (in >> token) poly.push_back(corner(token, points.size(), uvCount, normals.size()));
                if (poly.size() < 3) throw std::runtime_error("face needs at least three vertices");
                ++model.faces;
                size_t id = material(model, ids, surface);
                auto& batches = model.batches;
                if (batches.empty() || batches.back().group != group || batches.back().material != id)
                    batches.push_back({group, id, int(model.vertices.size()), 0});

                // 本模型仅含凸面。把第 0 个角与连续两个角连接为三角扇。
                for (size_t i=1; i+1<poly.size(); ++i) {
                    Corner tri[] = {poly[0], poly[i], poly[i+1]};
                    Vec3 a = points[tri[0].p], b = points[tri[1].p], c = points[tri[2].p];
                    Vec3 normal = unit(cross(b-a, c-a));
                    if (dot(normal,normal) < .5f) { ++model.skipped; continue; }
                    for (Corner v : tri) {
                        Vec3 n = v.n >= 0 ? normals[v.n] : normal;
                        if (dot(n,n) < .5f) n = normal;
                        model.vertices.push_back({points[v.p], n});
                    }
                    batches.back().count += 3;
                }
            }
        }
    } catch (const std::exception& e) {
        throw std::runtime_error(file.u8string()+":"+std::to_string(lineNumber)+" "+e.what());
    }
    if (model.vertices.empty()) throw std::runtime_error("No usable triangles in " + file.u8string());
    model.positions = points.size();
    Vec3 lo = model.vertices.front().position, hi = lo;
    for (const auto& v : model.vertices) {
        auto p = v.position;
        lo = {std::min(lo.x,p.x), std::min(lo.y,p.y), std::min(lo.z,p.z)};
        hi = {std::max(hi.x,p.x), std::max(hi.y,p.y), std::max(hi.z,p.z)};
    }
    model.center = (lo+hi)*.5f;
    Vec3 extent = hi-lo;
    model.factor = 11.28f / std::max({extent.x, extent.y, extent.z});
    model.bottom = model.world(lo).y;
    return model;
}
