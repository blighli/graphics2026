#pragma once

#include <glad/glad.h>
#include <assimp/scene.h>
#include <stb_image.h>

#include "ResourcePath.h"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

class TextureLibrary {
public:
    TextureLibrary() = default;

    ~TextureLibrary() {
        clear();
    }

    TextureLibrary(const TextureLibrary&) = delete;
    TextureLibrary& operator=(const TextureLibrary&) = delete;

    TextureLibrary(TextureLibrary&& other) noexcept
        : m_cache(std::move(other.m_cache)) {
        other.m_cache.clear();
    }

    TextureLibrary& operator=(TextureLibrary&& other) noexcept {
        if (this != &other) {
            clear();
            m_cache = std::move(other.m_cache);
            other.m_cache.clear();
        }
        return *this;
    }

    void clear() {
        for (const auto& kv : m_cache) {
            if (kv.second != 0) {
                glDeleteTextures(1, &kv.second);
            }
        }
        m_cache.clear();
    }

    size_t count() const {
        return m_cache.size();
    }

    // Shared 1x1 white texture bound to unused sampler2D units to avoid Metal/GL unbound-unit warnings.
    static GLuint dummyWhiteTexture() {
        static GLuint s_tex = 0;
        if (s_tex == 0) {
            const unsigned char white[4] = {255, 255, 255, 255};
            glGenTextures(1, &s_tex);
            glBindTexture(GL_TEXTURE_2D, s_tex);
            glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
        return s_tex;
    }

    // Load texture from external path or Assimp embedded texture ("*0", etc.) with caching.
    GLuint loadTexture(const aiScene* scene,
                       const std::filesystem::path& modelDir,
                       const std::string& rawTexPath,
                       bool isSRGB) {
        if (rawTexPath.empty()) return 0;

        // Normalize Windows backslashes to forward slashes.
        std::string normalized = rawTexPath;
        std::replace(normalized.begin(), normalized.end(), '\\', '/');

        const std::string cacheKey = normalized + (isSRGB ? "|srgb" : "|lin");
        auto it = m_cache.find(cacheKey);
        if (it != m_cache.end()) {
            return it->second;
        }

        // 1. Check Assimp embedded texture (supports "*0" or matching filename).
        if (scene != nullptr) {
            const aiTexture* embedded = scene->GetEmbeddedTexture(rawTexPath.c_str());
            if (!embedded && normalized != rawTexPath) {
                embedded = scene->GetEmbeddedTexture(normalized.c_str());
            }
            if (embedded != nullptr) {
                GLuint texId = uploadEmbeddedTexture(embedded, isSRGB);
                if (texId != 0) {
                    m_cache.emplace(cacheKey, texId);
                    return texId;
                }
            }
        }

        // 2. Resolve external image file path with helpful fallbacks.
        std::filesystem::path resolved = resolveTextureFile(modelDir, normalized);
        if (resolved.empty()) {
            std::cerr << "[Texture] Warning: could not find texture '" << rawTexPath
                      << "' relative to " << modelDir << " (falling back to material color)\n";
            return 0;
        }

        // Assimp uses aiProcess_FlipUVs, so stbi does not need to flip vertically.
        stbi_set_flip_vertically_on_load(0);
        int width = 0;
        int height = 0;
        int channels = 0;
        unsigned char* data = stbi_load(resolved.string().c_str(), &width, &height, &channels, 0);
        if (!data) {
            std::cerr << "[Texture] Warning: stbi_load failed for '" << resolved << "': "
                      << (stbi_failure_reason() ? stbi_failure_reason() : "unknown error") << "\n";
            return 0;
        }

        GLuint texId = uploadPixels(data, width, height, channels, isSRGB);
        stbi_image_free(data);

        if (texId != 0) {
            m_cache.emplace(cacheKey, texId);
        }
        return texId;
    }

private:
    std::unordered_map<std::string, GLuint> m_cache;

    static std::filesystem::path resolveTextureFile(const std::filesystem::path& modelDir,
                                                    const std::string& normalizedPath) {
        namespace fs = std::filesystem;
        std::error_code ec;

        fs::path p(normalizedPath);
        if (p.is_absolute() && fs::exists(p, ec)) {
            return p;
        }

        const std::vector<fs::path> candidates = {
            modelDir / p,
            modelDir / p.filename(),
            modelDir / "textures" / p.filename(),
            modelDir / "Textures" / p.filename(),
            modelDir.parent_path() / "textures" / p.filename()
        };

        for (const auto& c : candidates) {
            if (!c.empty() && fs::exists(c, ec) && fs::is_regular_file(c, ec)) {
                return c;
            }
        }

        // Case-insensitive search in modelDir and modelDir/textures.
        const std::string targetLower = ResourcePath::toLowerCopy(p.filename().string());
        for (const auto& dir : {modelDir, modelDir / "textures"}) {
            if (!fs::exists(dir, ec) || !fs::is_directory(dir, ec)) continue;
            for (const auto& entry : fs::directory_iterator(dir, ec)) {
                if (entry.is_regular_file(ec) &&
                    ResourcePath::toLowerCopy(entry.path().filename().string()) == targetLower) {
                    return entry.path();
                }
            }
        }

        return {};
    }

    static GLuint uploadEmbeddedTexture(const aiTexture* tex, bool isSRGB) {
        if (tex->mHeight == 0) {
            // Compressed image data (PNG/JPG/etc.) stored in pcData with mWidth bytes.
            stbi_set_flip_vertically_on_load(0);
            int width = 0, height = 0, channels = 0;
            unsigned char* data = stbi_load_from_memory(
                reinterpret_cast<const unsigned char*>(tex->pcData),
                static_cast<int>(tex->mWidth),
                &width, &height, &channels, 0);
            if (!data) {
                std::cerr << "[Texture] Warning: failed to decode embedded compressed texture\n";
                return 0;
            }
            GLuint id = uploadPixels(data, width, height, channels, isSRGB);
            stbi_image_free(data);
            return id;
        }

        // Uncompressed ARGB8888 (aiTexel has b, g, r, a fields).
        const int width = static_cast<int>(tex->mWidth);
        const int height = static_cast<int>(tex->mHeight);
        std::vector<unsigned char> rgba(static_cast<size_t>(width) * static_cast<size_t>(height) * 4);
        for (size_t i = 0; i < static_cast<size_t>(width) * static_cast<size_t>(height); ++i) {
            rgba[i * 4 + 0] = tex->pcData[i].r;
            rgba[i * 4 + 1] = tex->pcData[i].g;
            rgba[i * 4 + 2] = tex->pcData[i].b;
            rgba[i * 4 + 3] = tex->pcData[i].a;
        }
        return uploadPixels(rgba.data(), width, height, 4, isSRGB);
    }

    static GLuint uploadPixels(const unsigned char* data,
                               int width,
                               int height,
                               int channels,
                               bool isSRGB) {
        if (!data || width <= 0 || height <= 0) return 0;

        GLenum srcFormat = GL_RGB;
        GLenum internalFormat = isSRGB ? GL_SRGB8 : GL_RGB8;

        if (channels == 1) {
            srcFormat = GL_RED;
            internalFormat = GL_R8;
        } else if (channels == 3) {
            srcFormat = GL_RGB;
            internalFormat = isSRGB ? GL_SRGB8 : GL_RGB8;
        } else if (channels == 4) {
            srcFormat = GL_RGBA;
            internalFormat = isSRGB ? GL_SRGB8_ALPHA8 : GL_RGBA8;
        } else {
            return 0;
        }

        GLuint texId = 0;
        glGenTextures(1, &texId);
        glBindTexture(GL_TEXTURE_2D, texId);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(internalFormat),
                     width, height, 0, srcFormat, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        // If grayscale texture (1 channel), swizzle R -> RGB so sampling returns grayscale instead of red.
        if (channels == 1) {
            GLint swizzleMask[] = {GL_RED, GL_RED, GL_RED, GL_ONE};
            glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzleMask);
        }

        glBindTexture(GL_TEXTURE_2D, 0);
        return texId;
    }
};
