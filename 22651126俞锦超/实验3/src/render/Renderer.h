#pragma once

#include "raytrace/RayTraceScene.h"
#include "shader/Shader.h"

#include <GL/glew.h>

#include <glm/glm.hpp>

#include <cstdint>
#include <string>

class Mesh;
class Scene;
class Lighting;
class Texture;
struct ModelMaterial;
struct RenderSettings;

// 3D 渲染器：统一的“G-buffer 几何通道 + 可切换光照通道”延迟渲染流程。
//
//   drawScene()
//     ├─ 几何通道  gbuffer/gbuffer.vert/.frag  -> 三张 G-buffer 纹理
//     └─ 光照通道（二选一，由 RenderSettings::lightingModel 决定）
//          ├─ Blinn-Phong  blinn_phong/blinn_phong.vert/.frag
//          └─ 光线追踪     ray_tracing/ray_tracing.vert/.frag + RayTraceScene(BVH)
//
// Renderer 只读取 Scene / Lighting 的数据；模型重新加载后通过 Scene::revision()
// 感知并在下一次绘制前重建 BVH，不需要 Scene 反过来持有渲染器指针。
class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // 加载三个着色器程序并创建全屏三角形所需的空 VAO。
    bool init(const std::string& shaderDir, std::string& error);

    // 根据场景渲染分辨率创建/调整 G-buffer；尺寸不变时直接返回。
    bool resize(int renderWidth, int renderHeight, std::string& error);

    // 绘制一帧 3D 场景到默认帧缓冲（0 号 FBO），不包含 ImGui 界面。
    // view / projection / viewPos 由 main.cpp 从当前视角控制器取得；
    // framebufferWidth/Height 是最终窗口帧缓冲尺寸，用于缩放到全屏。
    void drawScene(const Scene& scene, const Lighting& lighting, const RenderSettings& settings,
                   const glm::mat4& view, const glm::mat4& projection, const glm::vec3& viewPos,
                   int framebufferWidth, int framebufferHeight);

    int renderWidth() const { return mRenderWidth; }
    int renderHeight() const { return mRenderHeight; }
    const std::string& lastError() const { return mLastError; }

private:
    bool createGbuffer(int width, int height, std::string& error);
    void releaseGbuffer();
    bool ensureResolveTarget(int width, int height, std::string& error);
    void releaseResolveTarget();

    void syncRayTraceScene(const Scene& scene);
    void drawGeometryPass(const Scene& scene, const glm::mat4& view, const glm::mat4& projection);
    void drawObject(const Mesh& mesh, const glm::mat4& model, const ModelMaterial& material,
                    const Texture* texture);
    void bindGbufferTextures() const;

    void drawBlinnPhongPass(const Lighting& lighting, const RenderSettings& settings,
                            const glm::mat4& view, const glm::mat4& projection,
                            const glm::vec3& viewPos);
    void drawRayTracingPass(const Scene& scene, const Lighting& lighting,
                            const RenderSettings& settings, const glm::mat4& view,
                            const glm::mat4& projection, const glm::vec3& viewPos);

    Shader mGbufferShader;
    Shader mBlinnPhongShader;
    Shader mRayTracingShader;

    GLuint mFullscreenVao = 0;

    // G-buffer 离屏目标（RT0 / RT1 / RT2 + 深度）。
    GLuint mGbufferFbo = 0;
    GLuint mGbufferTextures[3] = {0, 0, 0};
    GLuint mGbufferDepth = 0;
    int mRenderWidth = 0;
    int mRenderHeight = 0;

    // 当场景渲染分辨率小于窗口时，光线追踪结果先写入该目标再放大到屏幕。
    GLuint mResolveFbo = 0;
    GLuint mResolveTexture = 0;
    int mResolveWidth = 0;
    int mResolveHeight = 0;

    RayTraceScene mRayTraceScene;
    std::uint64_t mUploadedSceneRevision = 0;
    bool mRaySceneValid = false;
    int mFrameIndex = 0;

    std::string mLastError;
};
