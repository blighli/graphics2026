#pragma once

#include "model/ModelData.h"
#include "raytrace/Bvh.h"

#include <GL/glew.h>

#include <glm/glm.hpp>

#include <string>

// 光线追踪加速结构的 GPU 端封装：
//   * 把 ModelData 的三角形变换到世界空间并构建 BVH；
//   * 把节点与三角形数组上传为 RGBA32F 纹理缓冲（Buffer Texture）；
//   * 提供 bind()，把两张缓冲纹理绑定到约定纹理单元供 ray_tracing.frag 访问。
// 选择纹理缓冲而不是 SSBO，是为了让整个项目保持在 OpenGL 3.3 Core。
class RayTraceScene {
public:
    static constexpr int kNodeTextureUnit = 4;
    static constexpr int kTriangleTextureUnit = 5;

    RayTraceScene() = default;
    ~RayTraceScene();

    RayTraceScene(const RayTraceScene&) = delete;
    RayTraceScene& operator=(const RayTraceScene&) = delete;

    // 根据模型与模型矩阵重建 BVH 并上传；失败时保留旧数据不变。
    bool init(const ModelData& model, const glm::mat4& modelMatrix, std::string& error);

    // 绑定缓冲纹理到 kNodeTextureUnit / kTriangleTextureUnit。
    void bind() const;

    int nodeCount() const { return static_cast<int>(mBvh.nodeCount()); }
    int triangleCount() const { return static_cast<int>(mBvh.triangleCount()); }
    bool valid() const { return mNodeTexture != 0 && mTriangleTexture != 0; }

private:
    void release();

    Bvh mBvh;
    GLuint mNodeBuffer = 0;
    GLuint mTriangleBuffer = 0;
    GLuint mNodeTexture = 0;
    GLuint mTriangleTexture = 0;
};
