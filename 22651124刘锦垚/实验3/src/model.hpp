#pragma once
#include "math3d.hpp"
#include <filesystem>
#include <string>
#include <vector>

namespace fs = std::filesystem;

struct Material {
    std::string name;
    Vec3 diffuse{.45f, .53f, .58f}, specular{.18f, .18f, .18f}, emission{};
    float gloss = 48;
};

struct Vertex {
    Vec3 position, normal;
};

struct Batch {
    std::string group;
    size_t material;
    int first, count;
};

struct Model {
    std::vector<Vertex> vertices;
    std::vector<Material> materials;
    std::vector<Batch> batches;
    size_t positions = 0, faces = 0, skipped = 0;
    Vec3 center;
    float factor = 1, bottom = 0;

    Mat4 transform() const { return scale(factor) * translate(center * -1); }
    Vec3 world(Vec3 p) const { return (p-center) * factor; }
};

Model loadObj(const fs::path& file);
std::string readText(const fs::path& file);
