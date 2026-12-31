#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Shader.h"

#include <array>
#include <cmath>
#include <string>
#include <vector>

struct DirectionalLight {
    bool enabled = true;
    glm::vec3 direction{-0.45f, -0.82f, -0.35f};
    glm::vec3 color{1.00f, 0.97f, 0.92f};
    float intensity = 0.65f;
};

struct PointLight {
    std::string name;
    bool enabled = true;
    glm::vec3 position{2.5f, 2.0f, 2.5f};
    glm::vec3 color{1.0f, 1.0f, 1.0f};
    float intensity = 1.4f;
    float constant = 1.0f;
    float linear = 0.09f;
    float quadratic = 0.032f;

    // Orbit animation parameters
    float orbitRadius = 2.8f;
    float orbitBaseY = 1.8f;
    float orbitBobAmp = 0.35f;
    float orbitPhase = 0.0f;
    float orbitSpeedMult = 1.0f;
};

struct SpotLight {
    bool enabled = true;
    bool attachedToCamera = true;
    glm::vec3 position{0.0f, 4.2f, 1.8f};
    glm::vec3 direction{0.0f, -0.90f, -0.43f};
    glm::vec3 color{1.00f, 0.98f, 0.93f};
    float intensity = 0.95f;
    float innerCutoffDeg = 14.0f;
    float outerCutoffDeg = 23.0f;
    float constant = 1.0f;
    float linear = 0.07f;
    float quadratic = 0.017f;
};

class LightManager {
public:
    static constexpr int MAX_POINT_LIGHTS = 4;

    DirectionalLight dirLight;
    std::array<PointLight, MAX_POINT_LIGHTS> pointLights;
    SpotLight spotLight;

    bool orbitEnabled = false;
    float orbitSpeed = 0.55f;
    float ambientStrength = 0.28f;

    LightManager() {
        applyDefaultPreset();
    }

    ~LightManager() {
        release();
    }

    LightManager(const LightManager&) = delete;
    LightManager& operator=(const LightManager&) = delete;

    void initMarkerGeometry() {
        release();
        buildSphereMesh(14, 24);
        buildRayMesh();
    }

    void applyDefaultPreset() {
        m_orbitTime = 0.0f;
        ambientStrength = 0.28f;
        orbitEnabled = false;
        orbitSpeed = 0.55f;

        dirLight.enabled = true;
        dirLight.direction = glm::normalize(glm::vec3(-0.45f, -0.82f, -0.35f));
        dirLight.color = glm::vec3(1.00f, 0.97f, 0.92f);
        dirLight.intensity = 0.36f;

        auto makeFixedPointLight = [](const std::string& label, bool on, const glm::vec3& pos,
                                      const glm::vec3& col, float inten, float speedMult) {
            PointLight pl;
            pl.name = label;
            pl.enabled = on;
            pl.position = pos;
            pl.color = col;
            pl.intensity = inten;
            pl.constant = 1.0f;
            pl.linear = 0.09f;
            pl.quadratic = 0.032f;
            pl.orbitRadius = std::max(std::hypot(pos.x, pos.z), 0.5f);
            pl.orbitBaseY = pos.y;
            pl.orbitBobAmp = 0.25f;
            pl.orbitPhase = std::atan2(pos.z, pos.x);
            pl.orbitSpeedMult = speedMult;
            return pl;
        };

        // 4 stationary point lights positioned at distinct azimuths & elevations around the model
        pointLights[0] = makeFixedPointLight(
            "Front-Right Key", true, {2.9f, 2.35f, 2.35f},
            {1.00f, 0.86f, 0.64f}, 1.45f, 1.0f);

        pointLights[1] = makeFixedPointLight(
            "Back-Left Rim", true, {-2.7f, 1.95f, -2.2f},
            {0.16f, 0.58f, 1.00f}, 1.85f, 1.0f);

        pointLights[2] = makeFixedPointLight(
            "Front-Left Fill", true, {-2.2f, 1.05f, 2.45f},
            {1.00f, 0.36f, 0.14f}, 1.55f, 1.0f);

        pointLights[3] = makeFixedPointLight(
            "Back-Right Accent", false, {2.4f, 2.55f, -2.1f},
            {0.18f, 0.95f, 0.58f}, 1.45f, -0.8f);

        spotLight.enabled = true;
        spotLight.attachedToCamera = true;
        spotLight.position = glm::vec3(0.0f, 4.0f, 2.0f);
        spotLight.direction = glm::normalize(glm::vec3(0.0f, -2.8f, -2.0f));
        spotLight.color = glm::vec3(1.00f, 0.96f, 0.88f);
        spotLight.intensity = 0.65f;
        spotLight.innerCutoffDeg = 14.0f;
        spotLight.outerCutoffDeg = 24.0f;
    }

    void setAllLights(bool enabled) {
        dirLight.enabled = enabled;
        for (auto& pl : pointLights) {
            pl.enabled = enabled;
        }
        spotLight.enabled = enabled;
    }

    void soloDirectional() {
        setAllLights(false);
        dirLight.enabled = true;
    }

    void soloPoint(int index) {
        if (index < 0 || index >= MAX_POINT_LIGHTS) return;
        setAllLights(false);
        pointLights[static_cast<size_t>(index)].enabled = true;
    }

    void soloSpot() {
        setAllLights(false);
        spotLight.enabled = true;
    }

    void applyVividRGBPreset() {
        ambientStrength = 0.35f;
        dirLight.enabled = true;
        dirLight.intensity = 0.25f;

        pointLights[0].enabled = true;
        pointLights[0].color = glm::vec3(1.00f, 0.22f, 0.25f);
        pointLights[0].intensity = 2.1f;

        pointLights[1].enabled = true;
        pointLights[1].color = glm::vec3(0.20f, 0.55f, 1.00f);
        pointLights[1].intensity = 2.2f;

        pointLights[2].enabled = true;
        pointLights[2].color = glm::vec3(0.22f, 1.00f, 0.45f);
        pointLights[2].intensity = 1.9f;

        pointLights[3].enabled = true;
        pointLights[3].color = glm::vec3(1.00f, 0.78f, 0.18f);
        pointLights[3].intensity = 1.6f;

        spotLight.enabled = false;
    }

    void applyStudioWhitePreset() {
        ambientStrength = 0.75f;
        dirLight.enabled = true;
        dirLight.color = glm::vec3(1.0f, 0.99f, 0.97f);
        dirLight.intensity = 0.85f;

        pointLights[0].enabled = true;
        pointLights[0].color = glm::vec3(1.0f, 0.97f, 0.92f);
        pointLights[0].intensity = 1.35f;

        pointLights[1].enabled = true;
        pointLights[1].color = glm::vec3(0.86f, 0.92f, 1.00f);
        pointLights[1].intensity = 1.15f;

        pointLights[2].enabled = true;
        pointLights[2].color = glm::vec3(1.00f, 0.94f, 0.86f);
        pointLights[2].intensity = 0.95f;

        pointLights[3].enabled = false;

        spotLight.enabled = true;
        spotLight.attachedToCamera = false;
        spotLight.position = glm::vec3(0.0f, 4.2f, 1.6f);
        spotLight.direction = glm::normalize(glm::vec3(0.0f, -3.2f, -1.6f));
        spotLight.color = glm::vec3(1.0f, 0.99f, 0.96f);
        spotLight.intensity = 1.45f;
    }

    void update(float deltaTime, const glm::vec3& cameraPos, const glm::vec3& cameraFront) {
        if (orbitEnabled) {
            m_orbitTime += deltaTime * orbitSpeed;
            updateOrbitPositions();
        }
        if (spotLight.attachedToCamera) {
            spotLight.position = cameraPos;
            spotLight.direction = glm::normalize(cameraFront);
        }
    }

    void uploadUniforms(const Shader& shader) const {
        shader.setFloat("uAmbientStrength", ambientStrength);

        // Directional light
        glm::vec3 dirN = glm::length(dirLight.direction) > 1e-5f
                             ? glm::normalize(dirLight.direction)
                             : glm::vec3(0.0f, -1.0f, 0.0f);
        shader.setBool("uDirLight.enabled", dirLight.enabled);
        shader.setVec3("uDirLight.direction", dirN);
        shader.setVec3("uDirLight.color", dirLight.color);
        shader.setFloat("uDirLight.intensity", dirLight.intensity);

        // Point lights
        for (int i = 0; i < MAX_POINT_LIGHTS; ++i) {
            const std::string prefix = "uPointLights[" + std::to_string(i) + "].";
            const auto& pl = pointLights[static_cast<size_t>(i)];
            shader.setBool(prefix + "enabled", pl.enabled);
            shader.setVec3(prefix + "position", pl.position);
            shader.setVec3(prefix + "color", pl.color);
            shader.setFloat(prefix + "intensity", pl.intensity);
            shader.setFloat(prefix + "constant", pl.constant);
            shader.setFloat(prefix + "linear", pl.linear);
            shader.setFloat(prefix + "quadratic", pl.quadratic);
        }

        // Spot light
        glm::vec3 spotDir = glm::length(spotLight.direction) > 1e-5f
                                ? glm::normalize(spotLight.direction)
                                : glm::vec3(0.0f, -1.0f, 0.0f);
        const float innerDeg = std::min(spotLight.innerCutoffDeg, spotLight.outerCutoffDeg - 0.5f);
        shader.setBool("uSpotLight.enabled", spotLight.enabled);
        shader.setVec3("uSpotLight.position", spotLight.position);
        shader.setVec3("uSpotLight.direction", spotDir);
        shader.setVec3("uSpotLight.color", spotLight.color);
        shader.setFloat("uSpotLight.intensity", spotLight.intensity);
        shader.setFloat("uSpotLight.cutOff", std::cos(glm::radians(innerDeg)));
        shader.setFloat("uSpotLight.outerCutOff", std::cos(glm::radians(spotLight.outerCutoffDeg)));
        shader.setFloat("uSpotLight.constant", spotLight.constant);
        shader.setFloat("uSpotLight.linear", spotLight.linear);
        shader.setFloat("uSpotLight.quadratic", spotLight.quadratic);
    }

    void drawMarkers(const Shader& markerShader,
                     const glm::mat4& view,
                     const glm::mat4& projection,
                     const glm::vec3& cameraPos) const {
        if (m_sphereVao == 0) return;

        markerShader.use();
        markerShader.setMat4("uView", view);
        markerShader.setMat4("uProjection", projection);
        markerShader.setVec3("uViewPos", cameraPos);

        // Draw glowing orbs for all active point lights
        markerShader.setBool("uFlatLine", false);
        glBindVertexArray(m_sphereVao);
        for (const auto& pl : pointLights) {
            if (!pl.enabled) continue;
            const float radius = 0.075f + 0.018f * glm::clamp(pl.intensity, 0.0f, 2.5f);
            glm::mat4 model(1.0f);
            model = glm::translate(model, pl.position);
            model = glm::scale(model, glm::vec3(radius));
            markerShader.setMat4("uModel", model);
            markerShader.setVec3("uColor", pl.color);
            glDrawElements(GL_TRIANGLES, m_sphereIndexCount, GL_UNSIGNED_INT, nullptr);
        }

        // Draw marker orb + direction indicator ray for the fixed (unattached) spotlight
        if (spotLight.enabled && !spotLight.attachedToCamera) {
            glm::mat4 model(1.0f);
            model = glm::translate(model, spotLight.position);
            model = glm::scale(model, glm::vec3(0.11f));
            markerShader.setMat4("uModel", model);
            markerShader.setVec3("uColor", spotLight.color);
            glDrawElements(GL_TRIANGLES, m_sphereIndexCount, GL_UNSIGNED_INT, nullptr);

            // Direction ray from spotlight toward target
            glm::vec3 dir = glm::length(spotLight.direction) > 1e-5f
                                ? glm::normalize(spotLight.direction)
                                : glm::vec3(0.0f, -1.0f, 0.0f);
            const std::array<glm::vec3, 2> rayVerts = {
                spotLight.position,
                spotLight.position + dir * 0.9f
            };
            glBindBuffer(GL_ARRAY_BUFFER, m_rayVbo);
            glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(rayVerts), rayVerts.data());

            markerShader.setBool("uFlatLine", true);
            markerShader.setMat4("uModel", glm::mat4(1.0f));
            markerShader.setVec3("uColor", spotLight.color);
            glBindVertexArray(m_rayVao);
            glDrawArrays(GL_LINES, 0, 2);
        }

        glBindVertexArray(0);
    }

    int activeLightCount() const {
        int c = dirLight.enabled ? 1 : 0;
        for (const auto& pl : pointLights) {
            if (pl.enabled) ++c;
        }
        if (spotLight.enabled) ++c;
        return c;
    }

private:
    float m_orbitTime = 0.0f;

    GLuint m_sphereVao = 0;
    GLuint m_sphereVbo = 0;
    GLuint m_sphereEbo = 0;
    GLsizei m_sphereIndexCount = 0;

    GLuint m_rayVao = 0;
    GLuint m_rayVbo = 0;

    void updateOrbitPositions() {
        for (auto& pl : pointLights) {
            const float angle = pl.orbitPhase + m_orbitTime * pl.orbitSpeedMult;
            pl.position.x = pl.orbitRadius * std::cos(angle);
            pl.position.z = pl.orbitRadius * std::sin(angle);
            pl.position.y = pl.orbitBaseY + pl.orbitBobAmp * std::sin(m_orbitTime * 1.5f);
        }
    }

    void buildSphereMesh(int stacks, int slices) {
        struct SphereVert {
            glm::vec3 pos;
            glm::vec3 norm;
        };

        std::vector<SphereVert> verts;
        std::vector<unsigned int> indices;
        verts.reserve(static_cast<size_t>((stacks + 1) * (slices + 1)));

        for (int i = 0; i <= stacks; ++i) {
            const float phi = glm::pi<float>() * static_cast<float>(i) / static_cast<float>(stacks);
            const float sp = std::sin(phi);
            const float cp = std::cos(phi);
            for (int j = 0; j <= slices; ++j) {
                const float theta = glm::two_pi<float>() * static_cast<float>(j) / static_cast<float>(slices);
                glm::vec3 n(sp * std::cos(theta), cp, sp * std::sin(theta));
                verts.push_back({n, n});
            }
        }

        const int stride = slices + 1;
        for (int i = 0; i < stacks; ++i) {
            for (int j = 0; j < slices; ++j) {
                unsigned int v00 = static_cast<unsigned int>(i * stride + j);
                unsigned int v10 = static_cast<unsigned int>((i + 1) * stride + j);
                unsigned int v01 = static_cast<unsigned int>(i * stride + (j + 1));
                unsigned int v11 = static_cast<unsigned int>((i + 1) * stride + (j + 1));
                indices.push_back(v00);
                indices.push_back(v10);
                indices.push_back(v11);
                indices.push_back(v00);
                indices.push_back(v11);
                indices.push_back(v01);
            }
        }

        m_sphereIndexCount = static_cast<GLsizei>(indices.size());

        glGenVertexArrays(1, &m_sphereVao);
        glGenBuffers(1, &m_sphereVbo);
        glGenBuffers(1, &m_sphereEbo);

        glBindVertexArray(m_sphereVao);
        glBindBuffer(GL_ARRAY_BUFFER, m_sphereVbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(verts.size() * sizeof(SphereVert)),
                     verts.data(),
                     GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_sphereEbo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(indices.size() * sizeof(unsigned int)),
                     indices.data(),
                     GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(SphereVert),
                              reinterpret_cast<void*>(offsetof(SphereVert, pos)));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(SphereVert),
                              reinterpret_cast<void*>(offsetof(SphereVert, norm)));
        glBindVertexArray(0);
    }

    void buildRayMesh() {
        const std::array<glm::vec3, 2> initVerts = {glm::vec3(0.0f), glm::vec3(0.0f, -1.0f, 0.0f)};
        glGenVertexArrays(1, &m_rayVao);
        glGenBuffers(1, &m_rayVbo);

        glBindVertexArray(m_rayVao);
        glBindBuffer(GL_ARRAY_BUFFER, m_rayVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(initVerts), initVerts.data(), GL_DYNAMIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), nullptr);
        glVertexAttrib3f(1, 0.0f, 1.0f, 0.0f);
        glBindVertexArray(0);
    }

    void release() {
        if (m_sphereEbo) { glDeleteBuffers(1, &m_sphereEbo); m_sphereEbo = 0; }
        if (m_sphereVbo) { glDeleteBuffers(1, &m_sphereVbo); m_sphereVbo = 0; }
        if (m_sphereVao) { glDeleteVertexArrays(1, &m_sphereVao); m_sphereVao = 0; }
        if (m_rayVbo) { glDeleteBuffers(1, &m_rayVbo); m_rayVbo = 0; }
        if (m_rayVao) { glDeleteVertexArrays(1, &m_rayVao); m_rayVao = 0; }
    }
};
