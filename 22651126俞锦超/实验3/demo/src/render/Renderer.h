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
//          ├─ Blinn-Phong  blinn_phong/blinn_phong.vert/.frag  -> 直接色调映射输出
//          └─ 光线追踪     ray_tracing/ray_tracing.vert/.frag  -> 线性 HDR
//               └─ 后处理  postprocess/denoise.frag（多轮 À-Trous 小波降噪，乒乓缓冲）
//               └─ 后处理  postprocess/composite.frag（曝光 + ACES + 伽马）
//                          + RayTraceScene(BVH)
//
// Renderer 只读取 Scene / Lighting 的数据；模型重新加载后通过 Scene::revision()
// 感知并在下一次绘制前重建 BVH，不需要 Scene 反过来持有渲染器指针。
class Renderer {
public:
    Renderer() = default;
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // 加载五个着色器程序并创建全屏三角形所需的空 VAO。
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
    bool ensureHdrTargets(int width, int height, std::string& error);
    void releaseHdrTargets();

    void syncRayTraceScene(const Scene& scene);
    void drawGeometryPass(const Scene& scene, const glm::mat4& view, const glm::mat4& projection,
                          float textureLodBias);
    void drawObject(const Mesh& mesh, const glm::mat4& model, const ModelMaterial& material,
                    const Texture* texture, float textureLodBias);
    void bindGbufferTextures() const;

    void drawBlinnPhongPass(const Lighting& lighting, const RenderSettings& settings,
                            const glm::mat4& view, const glm::mat4& projection,
                            const glm::vec3& viewPos);
    // 光线追踪通道输出线性 HDR 到当前绑定的帧缓冲（mHdrFbos[0]）。
    void drawRayTracingPass(const Scene& scene, const Lighting& lighting,
                            const RenderSettings& settings, const glm::mat4& view,
                            const glm::mat4& projection, const glm::vec3& viewPos);
    // 以 À-Trous 小波滤波对 mHdrTextures 做迭代降噪，返回最终结果所在的纹理下标（0/1）。
    int drawDenoisePasses(const RenderSettings& settings);
    // 把降噪后的 HDR 颜色做曝光 / ACES / 伽马编码，绘制到当前绑定的帧缓冲。
    void drawCompositePass(const Lighting& lighting, int inputTextureIndex);

    Shader mGbufferShader;
    Shader mBlinnPhongShader;
    Shader mRayTracingShader;
    Shader mDenoiseShader;
    Shader mCompositeShader;

    GLuint mFullscreenVao = 0;

    // G-buffer 离屏目标（RT0 / RT1 / RT2 + 深度）。
    GLuint mGbufferFbo = 0;
    GLuint mGbufferTextures[3] = {0, 0, 0};
    GLuint mGbufferDepth = 0;
    int mRenderWidth = 0;
    int mRenderHeight = 0;

    // 光线追踪 HDR 乒乓缓冲（RGBA16F）：FBO[0] 接收原始光照，降噪在 [0]/[1] 间交替。
    GLuint mHdrFbos[2] = {0, 0};
    GLuint mHdrTextures[2] = {0, 0};
    int mHdrWidth = 0;
    int mHdrHeight = 0;

    // 当场景渲染分辨率小于窗口时，合成后的 LDR 结果先写入该目标再放大到屏幕。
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
