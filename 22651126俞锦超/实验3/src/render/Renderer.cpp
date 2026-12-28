#include "render/Renderer.h"

#include "lighting/Lighting.h"
#include "model/ModelData.h"
#include "render/RenderSettings.h"
#include "scene/Mesh.h"
#include "scene/Scene.h"
#include "texture/Texture.h"

#include <glm/gtc/matrix_inverse.hpp>

#include <cstdio>
#include <utility>

Renderer::~Renderer() {
    releaseResolveTarget();
    releaseGbuffer();
    if (mFullscreenVao != 0) {
        glDeleteVertexArrays(1, &mFullscreenVao);
        mFullscreenVao = 0;
    }
}

bool Renderer::init(const std::string& shaderDir, std::string& error) {
    if (!mGbufferShader.loadFromFiles(shaderDir + "/gbuffer/gbuffer.vert",
                                      shaderDir + "/gbuffer/gbuffer.frag", error)) {
        return false;
    }
    if (!mBlinnPhongShader.loadFromFiles(shaderDir + "/blinn_phong/blinn_phong.vert",
                                         shaderDir + "/blinn_phong/blinn_phong.frag", error)) {
        return false;
    }
    if (!mRayTracingShader.loadFromFiles(shaderDir + "/ray_tracing/ray_tracing.vert",
                                         shaderDir + "/ray_tracing/ray_tracing.frag", error)) {
        return false;
    }

    // 全屏三角形通过 gl_VertexID 生成顶点，但核心模式下必须绑定一个 VAO 才能 draw。
    glGenVertexArrays(1, &mFullscreenVao);
    std::printf("[render] 着色器加载完成: gbuffer + blinn_phong + ray_tracing\n");
    return true;
}

// ------------------------------------------------------------------
// G-buffer 与缩放目标
// ------------------------------------------------------------------

void Renderer::releaseGbuffer() {
    if (mGbufferDepth != 0) {
        glDeleteRenderbuffers(1, &mGbufferDepth);
        mGbufferDepth = 0;
    }
    if (mGbufferTextures[0] != 0) {
        glDeleteTextures(3, mGbufferTextures);
        mGbufferTextures[0] = mGbufferTextures[1] = mGbufferTextures[2] = 0;
    }
    if (mGbufferFbo != 0) {
        glDeleteFramebuffers(1, &mGbufferFbo);
        mGbufferFbo = 0;
    }
    mRenderWidth = 0;
    mRenderHeight = 0;
}

bool Renderer::createGbuffer(int width, int height, std::string& error) {
    if (width <= 0 || height <= 0) {
        error = "G-buffer 尺寸无效";
        return false;
    }
    releaseGbuffer();

    glGenFramebuffers(1, &mGbufferFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, mGbufferFbo);

    const GLint internalFormats[3] = {GL_RGBA16F, GL_RGBA16F, GL_RGBA32F};
    const GLenum attachments[3] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1,
                                   GL_COLOR_ATTACHMENT2};
    glGenTextures(3, mGbufferTextures);

    for (int i = 0; i < 3; ++i) {
        glBindTexture(GL_TEXTURE_2D, mGbufferTextures[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, internalFormats[i], width, height, 0,
                     GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, attachments[i], GL_TEXTURE_2D,
                               mGbufferTextures[i], 0);
    }

    glGenRenderbuffers(1, &mGbufferDepth);
    glBindRenderbuffer(GL_RENDERBUFFER, mGbufferDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, width, height);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, mGbufferDepth);

    glDrawBuffers(3, attachments);
    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindRenderbuffer(GL_RENDERBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    while (glGetError() != GL_NO_ERROR) {
    }

    if (status != GL_FRAMEBUFFER_COMPLETE) {
        releaseGbuffer();
        error = "G-buffer 帧缓冲不完整（状态 " + std::to_string(static_cast<unsigned>(status)) +
                "），当前驱动可能不支持浮点颜色附件";
        return false;
    }

    mRenderWidth = width;
    mRenderHeight = height;
    std::printf("[render] G-buffer 已创建: %d x %d（RGBA16F + RGBA16F + RGBA32F）\n", width, height);
    return true;
}

bool Renderer::resize(int renderWidth, int renderHeight, std::string& error) {
    if (mGbufferFbo != 0 && renderWidth == mRenderWidth && renderHeight == mRenderHeight) {
        return true;
    }
    return createGbuffer(renderWidth, renderHeight, error);
}

void Renderer::releaseResolveTarget() {
    if (mResolveTexture != 0) {
        glDeleteTextures(1, &mResolveTexture);
        mResolveTexture = 0;
    }
    if (mResolveFbo != 0) {
        glDeleteFramebuffers(1, &mResolveFbo);
        mResolveFbo = 0;
    }
    mResolveWidth = 0;
    mResolveHeight = 0;
}

bool Renderer::ensureResolveTarget(int width, int height, std::string& error) {
    if (mResolveFbo != 0 && mResolveWidth == width && mResolveHeight == height) {
        return true;
    }
    releaseResolveTarget();

    glGenFramebuffers(1, &mResolveFbo);
    glBindFramebuffer(GL_FRAMEBUFFER, mResolveFbo);
    glGenTextures(1, &mResolveTexture);
    glBindTexture(GL_TEXTURE_2D, mResolveTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, mResolveTexture, 0);

    const GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        error = "缩放输出帧缓冲不完整";
        releaseResolveTarget();
        return false;
    }
    mResolveWidth = width;
    mResolveHeight = height;
    return true;
}

// ------------------------------------------------------------------
// BVH 同步与几何通道
// ------------------------------------------------------------------

void Renderer::syncRayTraceScene(const Scene& scene) {
    if (!scene.hasModel()) {
        mRaySceneValid = false;
        return;
    }
    if (mUploadedSceneRevision == scene.revision() && mRaySceneValid) {
        return;
    }

    std::string error;
    if (mRayTraceScene.init(scene.modelData(), scene.modelMatrix(), error)) {
        mRaySceneValid = true;
        mLastError.clear();
    } else {
        mRaySceneValid = false;
        mLastError = error;
        std::fprintf(stderr, "[raytrace] 加速结构构建失败，将回退到 Blinn-Phong: %s\n",
                     error.c_str());
    }
    mUploadedSceneRevision = scene.revision();
}

void Renderer::drawObject(const Mesh& mesh, const glm::mat4& model, const ModelMaterial& material,
                          const Texture* texture) {
    mGbufferShader.setMat4("uModel", model);
    mGbufferShader.setMat3("uNormalMatrix", glm::mat3(glm::inverseTranspose(model)));
    mGbufferShader.setVec3("uBaseColor", material.baseColor);
    mGbufferShader.setFloat("uRoughness", material.roughness);
    mGbufferShader.setFloat("uMetallic", material.metallic);
    mGbufferShader.setFloat("uSpecular", material.specular);

    const bool useTexture = texture != nullptr && texture->valid();
    mGbufferShader.setBool("uUseTexture", useTexture);
    if (useTexture) {
        texture->bind(GL_TEXTURE0);
    }
    mesh.draw();
}

void Renderer::drawGeometryPass(const Scene& scene, const glm::mat4& view,
                                const glm::mat4& projection) {
    glBindFramebuffer(GL_FRAMEBUFFER, mGbufferFbo);
    glViewport(0, 0, mRenderWidth, mRenderHeight);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);       // 导入模型可能绕序不一致，统一双面渲染
    glDisable(GL_FRAMEBUFFER_SRGB); // 颜色统一在线性空间计算
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClearDepth(1.0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    mGbufferShader.use();
    mGbufferShader.setMat4("uView", view);
    mGbufferShader.setMat4("uProjection", projection);
    mGbufferShader.setInt("uTexture", 0);

    // 模型与地面都写入 G-buffer，由后续光照通道统一着色。
    drawObject(scene.modelMesh(), scene.modelMatrix(), scene.modelMaterial(), nullptr);
    drawObject(scene.groundMesh(), glm::mat4(1.0f), scene.groundMaterial(), &scene.gridTexture());

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

void Renderer::bindGbufferTextures() const {
    // 纹理单元约定：0 = RT0 反照率/粗糙度，1 = RT1 法线/金属度，2 = RT2 位置/高光
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, mGbufferTextures[0]);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, mGbufferTextures[1]);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, mGbufferTextures[2]);
    glActiveTexture(GL_TEXTURE0);
}

// ------------------------------------------------------------------
// 光照通道 A：Blinn-Phong
// ------------------------------------------------------------------

void Renderer::drawBlinnPhongPass(const Lighting& lighting, const RenderSettings& /*settings*/,
                                  const glm::mat4& view, const glm::mat4& projection,
                                  const glm::vec3& viewPos) {
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    mBlinnPhongShader.use();
    bindGbufferTextures();
    mBlinnPhongShader.setInt("uGAlbedoRoughness", 0);
    mBlinnPhongShader.setInt("uGNormalMetallic", 1);
    mBlinnPhongShader.setInt("uGWorldPosSpecular", 2);
    mBlinnPhongShader.setVec3("uViewPos", viewPos);
    mBlinnPhongShader.setMat4("uInvViewProj", glm::inverse(projection * view));
    lighting.upload(mBlinnPhongShader);

    glBindVertexArray(mFullscreenVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}

// ------------------------------------------------------------------
// 光照通道 B：光线追踪
// ------------------------------------------------------------------

void Renderer::drawRayTracingPass(const Scene& scene, const Lighting& lighting,
                                  const RenderSettings& settings, const glm::mat4& view,
                                  const glm::mat4& projection, const glm::vec3& viewPos) {
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);

    mRayTracingShader.use();
    bindGbufferTextures();

    // 纹理单元 3：地面网格贴图（反射命中地面时采样）
    scene.gridTexture().bind(GL_TEXTURE3);
    // 纹理单元 4/5：BVH 节点与三角形（Buffer Texture）
    mRayTraceScene.bind();

    mRayTracingShader.setInt("uGAlbedoRoughness", 0);
    mRayTracingShader.setInt("uGNormalMetallic", 1);
    mRayTracingShader.setInt("uGWorldPosSpecular", 2);
    mRayTracingShader.setInt("uGridTexture", 3);
    mRayTracingShader.setInt("uBvhNodes", RayTraceScene::kNodeTextureUnit);
    mRayTracingShader.setInt("uBvhTriangles", RayTraceScene::kTriangleTextureUnit);
    mRayTracingShader.setInt("uBvhNodeCount", mRayTraceScene.nodeCount());

    mRayTracingShader.setFloat("uGroundHalfSize", Scene::kGroundHalfSize);
    mRayTracingShader.setFloat("uGroundUvTiles", Scene::kGroundUvTiles);
    mRayTracingShader.setVec3("uModelBaseColor", scene.modelMaterial().baseColor);

    mRayTracingShader.setInt("uRayShadows", settings.rayShadows ? 1 : 0);
    mRayTracingShader.setInt("uRayReflections", settings.rayReflections ? 1 : 0);
    mRayTracingShader.setInt("uRayAO", settings.rayAmbientOcclusion ? 1 : 0);
    mRayTracingShader.setInt("uShadowSamples", settings.shadowSamples);
    mRayTracingShader.setInt("uAoSamples", settings.aoSamples);
    mRayTracingShader.setFloat("uAoRadius", settings.aoRadius);
    mRayTracingShader.setInt("uFrameIndex", mFrameIndex);

    mRayTracingShader.setVec3("uViewPos", viewPos);
    mRayTracingShader.setMat4("uInvViewProj", glm::inverse(projection * view));
    lighting.upload(mRayTracingShader);

    glBindVertexArray(mFullscreenVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    ++mFrameIndex;
}

// ------------------------------------------------------------------
// 一帧绘制入口
// ------------------------------------------------------------------

void Renderer::drawScene(const Scene& scene, const Lighting& lighting,
                         const RenderSettings& settings, const glm::mat4& view,
                         const glm::mat4& projection, const glm::vec3& viewPos,
                         int framebufferWidth, int framebufferHeight) {
    if (mGbufferFbo == 0 || mRenderWidth <= 0 || mRenderHeight <= 0) {
        return;
    }

    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_FRAMEBUFFER_SRGB);

    // 场景模型变化时重建 BVH（只在光线追踪渲染时真正用到）。
    syncRayTraceScene(scene);

    // 1) 几何通道：光栅化模型与地面到 G-buffer。
    drawGeometryPass(scene, view, projection);

    // 2) 光照通道：选择目标帧缓冲（降分辨率时先写入离屏目标再放大）。
    const bool needsResolve = (mRenderWidth != framebufferWidth ||
                               mRenderHeight != framebufferHeight);
    GLuint targetFbo = 0;
    if (needsResolve) {
        std::string resolveError;
        if (ensureResolveTarget(mRenderWidth, mRenderHeight, resolveError)) {
            targetFbo = mResolveFbo;
        } else {
            std::fprintf(stderr, "[render] %s\n", resolveError.c_str());
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, targetFbo);
    glViewport(0, 0, mRenderWidth, mRenderHeight);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);

    const bool useRayTracing = settings.lightingModel == LightingModel::RayTracing &&
                               mRaySceneValid && mRayTraceScene.valid();
    if (useRayTracing) {
        drawRayTracingPass(scene, lighting, settings, view, projection, viewPos);
    } else {
        drawBlinnPhongPass(lighting, settings, view, projection, viewPos);
    }

    // 3) 放大到默认帧缓冲（全屏分辨率时 targetFbo 就是 0，无需拷贝）。
    if (targetFbo == mResolveFbo) {
        glBindFramebuffer(GL_READ_FRAMEBUFFER, mResolveFbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glBlitFramebuffer(0, 0, mRenderWidth, mRenderHeight,
                          0, 0, framebufferWidth, framebufferHeight,
                          GL_COLOR_BUFFER_BIT, GL_LINEAR);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    // 恢复绘制 2D UI 所需的干净状态。
    glBindVertexArray(0);
    glUseProgram(0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    for (int unit = 3; unit <= 5; ++unit) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, 0);
        glBindTexture(GL_TEXTURE_BUFFER, 0);
    }
    glActiveTexture(GL_TEXTURE0);
    glDepthMask(GL_TRUE);
    glDisable(GL_DEPTH_TEST);
}
