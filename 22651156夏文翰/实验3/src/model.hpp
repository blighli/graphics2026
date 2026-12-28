#pragma once

#include "math3d.hpp"

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace gm {

struct Vertex {
    Vec3 pos{};
    Vec3 normal{};
    Vec2 uv{};
    Vec4 tangent{1.0f, 0.0f, 0.0f, 1.0f};
};

struct Material {
    std::string name = "default";
    Vec3 albedo{0.76f, 0.74f, 0.70f};
    Vec3 emissive{0.0f, 0.0f, 0.0f};
    float metallic = 0.0f;
    float roughness = 0.55f;
    std::filesystem::path albedo_map;
    std::filesystem::path normal_map;
    std::filesystem::path roughness_map;
    std::filesystem::path metallic_map;
};

struct MeshBatch {
    int material_index = 0;
    std::string group_name = "default";
    bool is_turntable = false;
    std::vector<Vertex> vertices;
};

struct ModelData {
    std::string source_name;
    std::vector<Material> materials;
    std::vector<MeshBatch> batches;
    std::size_t raw_positions = 0;
    std::size_t raw_faces = 0;
    std::size_t triangle_count = 0;
    Vec3 bounds_min{};
    Vec3 bounds_max{};
    Vec3 turntable_pivot{};
    bool has_turntable = false;
};

// Loads an OBJ (+ optional MTL) or STL (binary or ASCII) model and normalizes it
// so XZ is centered at 0, min_y == 0, and the longest axis equals 4.0 units.
// Strong guarantee: on failure, returns false with err populated and leaves out untouched.
bool load_model(const std::filesystem::path &path, ModelData &out, std::string &err);

}  // namespace gm
