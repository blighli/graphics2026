#pragma once
#include "camera.hpp"
#include <filesystem>
#include <vector>

struct Material {
    Vec kd{.76f,.78f,.81f}, specular{.18f,.18f,.18f}, emission{};
    float power=32;
};
struct Vertex { Vec position, normal; Material material; };
struct Model {
    std::vector<Vertex> triangles;
    Vec center;
    float radius=0;
    int faces=0, positions=0;
};
Model readObj(const std::filesystem::path& file);
