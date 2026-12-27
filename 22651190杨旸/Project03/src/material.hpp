#pragma once
#include "exhibit.hpp"
struct Texture {
    unsigned id = 0;
    Texture() = default;
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&)=delete;
    ~Texture();
};
std::shared_ptr<Texture> textureFor(const fs::path& file);
void applyMaterial(unsigned program, const std::string& name, const Material& m);
