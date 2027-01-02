#pragma once
#include <filesystem>
#include <span>
#include <memory>
#include <string>
#include <vector>
#include <cstdint>

namespace town {
// The rendering boundary is a synchronous typed-array call. The scripting layer
// never gets GL handles or native pointers. All retained geometry lives here.
class Stage {
    struct Impl;
    std::unique_ptr<Impl> p;

  public:
    using Floats = std::span<const float>;
    explicit Stage(const std::filesystem::path& shaderFolder, int quality);
    ~Stage();
    void shape(int id, int kind, Floats recipe);
    void custom(int id, Floats xyz, Floats colors, Floats uv, std::span<const uint32_t> indices);
    void release(int id, bool texture);
    void texture(int id, int w, int h, std::span<const uint8_t> pixels, bool srgb);
    float intersect(int id, Floats query);
    void bounds(int id, Floats mat, std::span<float> result);
    void draw(Floats scene, int w, int h, std::span<uint8_t> output);
    std::string stats() const;
};
} // namespace town
