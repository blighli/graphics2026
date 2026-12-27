#pragma once
#include <filesystem>
#include <map>
#include <string>
#include <vector>
#include <glm/glm.hpp>

namespace fs = std::filesystem;
struct Vertex {
    glm::vec3 position, normal;
    glm::vec2 uv;
};
struct Material {
    glm::vec3 kd{1}, ks{0};
    float ns = 32;
    fs::path texture;
    std::vector<Vertex> vertices;
};
struct Model {
    glm::vec3 low{1e30f}, high{-1e30f};
    std::map<std::string, Material> parts;
};
Model loadModel(const fs::path& path);
