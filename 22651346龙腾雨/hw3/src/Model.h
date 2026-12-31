#pragma once

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Mesh.h"
#include "ResourcePath.h"
#include "Shader.h"
#include "Texture.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <limits>
#include <string>
#include <vector>

struct ModelStats {
    std::string filePath;
    std::string fileName;
    std::string formatTag;
    size_t meshCount = 0;
    size_t vertexCount = 0;
    size_t triangleCount = 0;
    size_t materialCount = 0;
    size_t textureCount = 0;

    glm::vec3 rawMinBounds{0.0f};
    glm::vec3 rawMaxBounds{0.0f};
    glm::vec3 rawSize{0.0f};

    glm::vec3 normalizedMinBounds{0.0f};
    glm::vec3 normalizedMaxBounds{0.0f};
    glm::vec3 normalizedCenter{0.0f, 1.0f, 0.0f};
    float normalizedRadius = 1.5f;
    float normalizeScale = 1.0f;
    double loadTimeMs = 0.0;
};

class Model {
public:
    Model() = default;

    bool loadFromFile(const std::string& inputPath, float targetMaxExtent = 2.6f) {
        const auto startTime = std::chrono::steady_clock::now();
        const std::filesystem::path resolved = ResourcePath::resolveAssetPath(inputPath);

        if (!std::filesystem::exists(resolved)) {
            m_lastError = "File does not exist: " + resolved.string();
            std::cerr << "[Model] Error: " << m_lastError << "\n";
            return false;
        }

        const std::string ext = ResourcePath::toLowerCopy(resolved.extension().string());

        Assimp::Importer importer;
        // Smooth normals crease threshold: smooth across curved surfaces (< 60 deg),
        // preserve crisp edges on mechanical corners (>= 60 deg).
        importer.SetPropertyFloat(AI_CONFIG_PP_GSN_MAX_SMOOTHING_ANGLE, 60.0f);

        unsigned int flags =
            aiProcess_Triangulate |
            aiProcess_GenSmoothNormals |
            aiProcess_FlipUVs |
            aiProcess_JoinIdenticalVertices |
            aiProcess_CalcTangentSpace |
            aiProcess_ImproveCacheLocality |
            aiProcess_SortByPType;

        // STL files only store flat per-face normals. Stripping them before JoinIdenticalVertices
        // allows Assimp to weld shared vertices and synthesize high-quality crease-aware smooth normals.
        if (ext == ".stl") {
            importer.SetPropertyInteger(AI_CONFIG_PP_RVC_FLAGS, aiComponent_NORMALS);
            flags |= aiProcess_RemoveComponent;
        }

        const aiScene* scene = importer.ReadFile(resolved.string(), flags);
        if (!scene || (scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) || !scene->mRootNode) {
            m_lastError = std::string("Assimp import failed: ") + importer.GetErrorString();
            std::cerr << "[Model] Error: " << m_lastError << "\n";
            return false;
        }

        // Load into temporary structures first so current model remains intact on failure.
        std::vector<Mesh> newMeshes;
        TextureLibrary newTextures;
        glm::vec3 minB(std::numeric_limits<float>::max());
        glm::vec3 maxB(std::numeric_limits<float>::lowest());
        size_t totalVerts = 0;
        size_t totalTris = 0;

        const std::filesystem::path modelDir = resolved.parent_path();

        processNode(scene->mRootNode, scene, glm::mat4(1.0f), modelDir,
                    newTextures, newMeshes, minB, maxB, totalVerts, totalTris);

        if (newMeshes.empty() || totalTris == 0) {
            m_lastError = "Model contains no renderable triangle geometry: " + resolved.string();
            std::cerr << "[Model] Error: " << m_lastError << "\n";
            return false;
        }

        // Compute AABB normalization matrix:
        //   - Center X & Z at world origin (0, 0)
        //   - Sit bottom cleanly on y = 0 ground plane
        //   - Uniformly scale longest AABB edge to targetMaxExtent
        const glm::vec3 rawSize = maxB - minB;
        const glm::vec3 rawCenter = 0.5f * (minB + maxB);
        const float maxExtent = std::max({rawSize.x, rawSize.y, rawSize.z, 1e-5f});
        const float scale = targetMaxExtent / maxExtent;

        glm::mat4 normMat(1.0f);
        normMat = glm::scale(normMat, glm::vec3(scale));
        normMat = glm::translate(normMat, glm::vec3(-rawCenter.x, -minB.y, -rawCenter.z));

        const glm::vec3 normMin = glm::vec3(normMat * glm::vec4(minB, 1.0f));
        const glm::vec3 normMax = glm::vec3(normMat * glm::vec4(maxB, 1.0f));
        const glm::vec3 normCenter = 0.5f * (normMin + normMax);
        const float normRadius = 0.5f * glm::length(normMax - normMin);

        // Commit loaded model
        m_meshes = std::move(newMeshes);
        m_textures = std::move(newTextures);
        m_normalizeMatrix = normMat;
        m_lastError.clear();

        const auto endTime = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(endTime - startTime).count();

        m_stats = ModelStats{};
        m_stats.filePath = resolved.string();
        m_stats.fileName = resolved.filename().string();
        m_stats.formatTag = formatLabelFromExt(ext);
        m_stats.meshCount = m_meshes.size();
        m_stats.vertexCount = totalVerts;
        m_stats.triangleCount = totalTris;
        m_stats.materialCount = scene->mNumMaterials;
        m_stats.textureCount = m_textures.count();
        m_stats.rawMinBounds = minB;
        m_stats.rawMaxBounds = maxB;
        m_stats.rawSize = rawSize;
        m_stats.normalizedMinBounds = normMin;
        m_stats.normalizedMaxBounds = normMax;
        m_stats.normalizedCenter = normCenter;
        m_stats.normalizedRadius = std::max(normRadius, 0.25f);
        m_stats.normalizeScale = scale;
        m_stats.loadTimeMs = ms;

        std::cout << "[Model] Loaded '" << m_stats.fileName << "' (" << m_stats.formatTag
                  << ") | Meshes: " << m_stats.meshCount
                  << " | Verts: " << m_stats.vertexCount
                  << " | Tris: " << m_stats.triangleCount
                  << " | Textures: " << m_stats.textureCount
                  << " | Time: " << ms << " ms\n";
        return true;
    }

    void draw(const Shader& shader,
              const glm::mat4& userTransform,
              bool enableTextures = true) const {
        const glm::mat4 baseMatrix = userTransform * m_normalizeMatrix;
        for (const auto& mesh : m_meshes) {
            mesh.draw(shader, baseMatrix, enableTextures);
        }
    }

    bool isLoaded() const { return !m_meshes.empty(); }
    const ModelStats& stats() const { return m_stats; }
    const std::string& lastError() const { return m_lastError; }
    const glm::mat4& normalizeMatrix() const { return m_normalizeMatrix; }

private:
    std::vector<Mesh> m_meshes;
    TextureLibrary m_textures;
    glm::mat4 m_normalizeMatrix{1.0f};
    ModelStats m_stats;
    std::string m_lastError;

    static glm::mat4 aiMat4ToGlm(const aiMatrix4x4& m) {
        // Assimp matrices are row-major; GLM matrices are column-major.
        glm::mat4 out;
        out[0][0] = m.a1; out[1][0] = m.a2; out[2][0] = m.a3; out[3][0] = m.a4;
        out[0][1] = m.b1; out[1][1] = m.b2; out[2][1] = m.b3; out[3][1] = m.b4;
        out[0][2] = m.c1; out[1][2] = m.c2; out[2][2] = m.c3; out[3][2] = m.c4;
        out[0][3] = m.d1; out[1][3] = m.d2; out[2][3] = m.d3; out[3][3] = m.d4;
        return out;
    }

    static std::string formatLabelFromExt(const std::string& ext) {
        if (ext == ".obj") return "OBJ";
        if (ext == ".3ds") return "3DS";
        if (ext == ".stl") return "STL";
        if (!ext.empty() && ext[0] == '.') {
            std::string up = ext.substr(1);
            std::transform(up.begin(), up.end(), up.begin(),
                           [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
            return up;
        }
        return "3D";
    }

    void processNode(const aiNode* node,
                     const aiScene* scene,
                     const glm::mat4& parentTransform,
                     const std::filesystem::path& modelDir,
                     TextureLibrary& textures,
                     std::vector<Mesh>& outMeshes,
                     glm::vec3& minB,
                     glm::vec3& maxB,
                     size_t& totalVerts,
                     size_t& totalTris) {
        const glm::mat4 globalTransform = parentTransform * aiMat4ToGlm(node->mTransformation);

        for (unsigned int i = 0; i < node->mNumMeshes; ++i) {
            const aiMesh* aMesh = scene->mMeshes[node->mMeshes[i]];
            if (!aMesh || aMesh->mNumVertices == 0 || aMesh->mNumFaces == 0) continue;
            if ((aMesh->mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0) continue;

            Mesh built = convertMesh(aMesh, scene, globalTransform, modelDir, textures, minB, maxB);
            if (built.triangleCount() > 0) {
                totalVerts += built.vertexCount();
                totalTris += built.triangleCount();
                outMeshes.push_back(std::move(built));
            }
        }

        for (unsigned int i = 0; i < node->mNumChildren; ++i) {
            processNode(node->mChildren[i], scene, globalTransform, modelDir,
                        textures, outMeshes, minB, maxB, totalVerts, totalTris);
        }
    }

    static Mesh convertMesh(const aiMesh* aMesh,
                            const aiScene* scene,
                            const glm::mat4& nodeTransform,
                            const std::filesystem::path& modelDir,
                            TextureLibrary& textures,
                            glm::vec3& minB,
                            glm::vec3& maxB) {
        std::vector<Vertex> vertices;
        vertices.reserve(aMesh->mNumVertices);

        const bool hasNormals = aMesh->HasNormals();
        const bool hasUVs = aMesh->HasTextureCoords(0);
        const bool hasTangents = aMesh->HasTangentsAndBitangents();

        for (unsigned int i = 0; i < aMesh->mNumVertices; ++i) {
            Vertex v;
            v.position = glm::vec3(aMesh->mVertices[i].x,
                                   aMesh->mVertices[i].y,
                                   aMesh->mVertices[i].z);

            if (hasNormals) {
                glm::vec3 n(aMesh->mNormals[i].x, aMesh->mNormals[i].y, aMesh->mNormals[i].z);
                float len = glm::length(n);
                v.normal = (len > 1e-6f && std::isfinite(len)) ? (n / len) : glm::vec3(0.0f, 1.0f, 0.0f);
            }

            if (hasUVs) {
                v.texCoords = glm::vec2(aMesh->mTextureCoords[0][i].x,
                                        aMesh->mTextureCoords[0][i].y);
            }

            if (hasTangents) {
                glm::vec3 t(aMesh->mTangents[i].x, aMesh->mTangents[i].y, aMesh->mTangents[i].z);
                float len = glm::length(t);
                v.tangent = (len > 1e-6f && std::isfinite(len)) ? (t / len) : glm::vec3(1.0f, 0.0f, 0.0f);
            }

            // Expand global AABB using node-transformed position.
            const glm::vec3 worldPos = glm::vec3(nodeTransform * glm::vec4(v.position, 1.0f));
            if (std::isfinite(worldPos.x) && std::isfinite(worldPos.y) && std::isfinite(worldPos.z)) {
                minB = glm::min(minB, worldPos);
                maxB = glm::max(maxB, worldPos);
            }

            vertices.push_back(v);
        }

        std::vector<unsigned int> indices;
        indices.reserve(static_cast<size_t>(aMesh->mNumFaces) * 3);
        for (unsigned int f = 0; f < aMesh->mNumFaces; ++f) {
            const aiFace& face = aMesh->mFaces[f];
            if (face.mNumIndices == 3) {
                indices.push_back(face.mIndices[0]);
                indices.push_back(face.mIndices[1]);
                indices.push_back(face.mIndices[2]);
            }
        }

        MaterialData mat = extractMaterial(aMesh, scene, modelDir, textures);
        std::string meshName = aMesh->mName.length > 0 ? aMesh->mName.C_Str() : "SubMesh";
        return Mesh(vertices, indices, mat, nodeTransform, std::move(meshName));
    }

    static MaterialData extractMaterial(const aiMesh* aMesh,
                                        const aiScene* scene,
                                        const std::filesystem::path& modelDir,
                                        TextureLibrary& textures) {
        MaterialData mat;
        if (!scene || aMesh->mMaterialIndex >= scene->mNumMaterials) {
            return mat;
        }

        const aiMaterial* aiMat = scene->mMaterials[aMesh->mMaterialIndex];
        aiString matName;
        if (aiMat->Get(AI_MATKEY_NAME, matName) == AI_SUCCESS && matName.length > 0) {
            mat.name = matName.C_Str();
        }

        aiColor3D color(0.0f, 0.0f, 0.0f);
        if (aiMat->Get(AI_MATKEY_COLOR_DIFFUSE, color) == AI_SUCCESS) {
            mat.diffuse = glm::clamp(glm::vec3(color.r, color.g, color.b), 0.0f, 1.0f);
        }
        if (aiMat->Get(AI_MATKEY_COLOR_AMBIENT, color) == AI_SUCCESS) {
            mat.ambient = glm::clamp(glm::vec3(color.r, color.g, color.b), 0.0f, 1.0f);
        }
        if (aiMat->Get(AI_MATKEY_COLOR_SPECULAR, color) == AI_SUCCESS) {
            mat.specular = glm::clamp(glm::vec3(color.r, color.g, color.b), 0.0f, 1.0f);
        }

        float shininess = 0.0f;
        if (aiMat->Get(AI_MATKEY_SHININESS, shininess) == AI_SUCCESS && shininess > 0.0f) {
            // Normalize edge cases (e.g. 3DS fractional shininess vs OBJ Phong exponent)
            if (shininess <= 1.0f) {
                shininess = 16.0f + shininess * 112.0f;
            }
            mat.shininess = glm::clamp(shininess, 8.0f, 256.0f);
        } else {
            mat.shininess = 48.0f;
        }

        // Load diffuse map (check both DIFFUSE and BASE_COLOR)
        aiString texPath;
        if (aiMat->GetTexture(aiTextureType_DIFFUSE, 0, &texPath) == AI_SUCCESS ||
            aiMat->GetTexture(aiTextureType_BASE_COLOR, 0, &texPath) == AI_SUCCESS) {
            mat.diffuseMap = textures.loadTexture(scene, modelDir, texPath.C_Str(), true);
        }

        // Load specular map
        if (aiMat->GetTexture(aiTextureType_SPECULAR, 0, &texPath) == AI_SUCCESS) {
            mat.specularMap = textures.loadTexture(scene, modelDir, texPath.C_Str(), false);
        }

        // Load normal / bump map
        if (aiMat->GetTexture(aiTextureType_NORMALS, 0, &texPath) == AI_SUCCESS) {
            mat.normalMap = textures.loadTexture(scene, modelDir, texPath.C_Str(), false);
        }

        // Graceful fallback for untextured / default materials (common in STL / raw OBJ).
        // Assimp's STL importer assigns DefaultMaterial with diffuse=(0.6,0.6,0.6) or near-white/black;
        // tune neutral sculpt material so multi-colored lights & speculars read with crisp depth.
        const bool isAssimpDefault = (mat.name == "DefaultMaterial" || mat.name == "Default");
        if (mat.diffuseMap == 0 && (glm::length(mat.diffuse) < 0.06f || isAssimpDefault)) {
            mat.diffuse = glm::vec3(0.58f, 0.57f, 0.56f);
        }
        if (mat.specularMap == 0 && (glm::length(mat.specular) < 0.06f || isAssimpDefault)) {
            mat.specular = glm::vec3(0.55f, 0.55f, 0.58f);
        }
        if (glm::length(mat.ambient) < 0.02f) {
            mat.ambient = mat.diffuse * 0.16f;
        }

        return mat;
    }
};
