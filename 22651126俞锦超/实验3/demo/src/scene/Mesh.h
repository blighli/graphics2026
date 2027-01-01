#pragma once

#include "model/ModelData.h"

#include <GL/glew.h>

#include <cstdint>
#include <string>
#include <vector>

// 三角形网格的 RAII 封装（VAO / VBO / EBO）。
// 顶点属性布局与 ModelVertex 一致：位置 loc=0、法线 loc=1、UV loc=2。
class Mesh {
public:
    Mesh() = default;
    ~Mesh();

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;

    // 把 CPU 端 ModelData 上传为静态索引网格。
    bool upload(const ModelData& model, std::string& error);

    // 地面：XZ 平面上的正方形，法线朝上，UV 在 [0, uvTiles] 内平铺。
    bool createGround(float halfSize, float uvTiles, std::string& error);

    void draw() const;
    bool valid() const { return mVao != 0; }
    GLsizei indexCount() const { return mIndexCount; }

private:
    bool uploadData(const std::vector<ModelVertex>& vertices,
                    const std::vector<std::uint32_t>& indices, std::string& error);
    void release();

    GLuint mVao = 0;
    GLuint mVbo = 0;
    GLuint mEbo = 0;
    GLsizei mIndexCount = 0;
};
