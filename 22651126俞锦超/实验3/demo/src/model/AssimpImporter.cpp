#include "model/AssimpImporter.h"

#include <assimp/Importer.hpp>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cctype>
#include <filesystem>

namespace {

// aiMatrix4x4 以“行主序”保存 4x4 矩阵（平移位于 a4/b4/c4），
// 而 glm::mat4 的构造函数按“列”接收参数，这里显式做转置式拷贝。
glm::mat4 toGlm(const aiMatrix4x4& m) {
    return glm::mat4(
        m.a1, m.b1, m.c1, m.d1,
        m.a2, m.b2, m.c2, m.d2,
        m.a3, m.b3, m.c3, m.d3,
        m.a4, m.b4, m.c4, m.d4);
}

// 递归遍历 Assimp 的场景节点树，把每个网格的顶点/索引转换到模型根空间。
void appendMesh(const aiMesh* mesh, const glm::mat4& world, ModelData& out) {
    if (mesh == nullptr || mesh->mNumVertices == 0 || mesh->mNumFaces == 0) {
        return;
    }
    // SortByPType 会把点/线拆到独立网格中，这里只接受三角形（Triangulate 后全是三角形）。
    if ((mesh->mPrimitiveTypes & aiPrimitiveType_TRIANGLE) == 0) {
        return;
    }

    const auto baseVertex = static_cast<std::uint32_t>(out.vertices.size());
    const bool hasNormals = mesh->HasNormals();
    const bool hasTexCoords = mesh->HasTextureCoords(0);
    const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(world)));

    for (unsigned i = 0; i < mesh->mNumVertices; ++i) {
        const aiVector3D& p = mesh->mVertices[i];
        ModelVertex vertex;
        vertex.position = glm::vec3(world * glm::vec4(p.x, p.y, p.z, 1.0f));
        if (hasNormals) {
            const aiVector3D& n = mesh->mNormals[i];
            const glm::vec3 transformed = normalMatrix * glm::vec3(n.x, n.y, n.z);
            const float len = glm::length(transformed);
            vertex.normal = len > 1e-8f ? transformed / len : glm::vec3(0.0f, 1.0f, 0.0f);
        } else {
            vertex.normal = glm::vec3(0.0f);  // 交给 ModelProcessor 补算法线
        }
        if (hasTexCoords) {
            const aiVector3D& uv = mesh->mTextureCoords[0][i];
            vertex.texCoord = glm::vec2(uv.x, uv.y);
        }
        out.vertices.push_back(vertex);
    }

    for (unsigned f = 0; f < mesh->mNumFaces; ++f) {
        const aiFace& face = mesh->mFaces[f];
        if (face.mNumIndices != 3) {
            continue;  // 理论上 Triangulate 后不会出现，做一层防御
        }
        bool valid = true;
        for (unsigned k = 0; k < 3; ++k) {
            if (face.mIndices[k] >= mesh->mNumVertices) {
                valid = false;
                break;
            }
        }
        if (!valid) {
            continue;
        }
        out.indices.push_back(baseVertex + face.mIndices[0]);
        out.indices.push_back(baseVertex + face.mIndices[1]);
        out.indices.push_back(baseVertex + face.mIndices[2]);
    }
}

void walkNode(const aiScene* scene, const aiNode* node, const glm::mat4& parent, ModelData& out) {
    const glm::mat4 world = parent * toGlm(node->mTransformation);
    for (unsigned i = 0; i < node->mNumMeshes; ++i) {
        const unsigned meshIndex = node->mMeshes[i];
        if (meshIndex < scene->mNumMeshes) {
            appendMesh(scene->mMeshes[meshIndex], world, out);
        }
    }
    for (unsigned i = 0; i < node->mNumChildren; ++i) {
        walkNode(scene, node->mChildren[i], world, out);
    }
}

// 读取第一个材质的漫反射色（OBJ/3DS 等格式都可能带有基础材质）。
ModelMaterial readMaterial(const aiScene* scene) {
    ModelMaterial material;
    if (scene->mNumMaterials == 0) {
        return material;
    }
    const aiMaterial* aiMat = scene->mMaterials[0];
    aiColor4D diffuse(1.0f, 1.0f, 1.0f, 1.0f);
    if (aiMat->Get(AI_MATKEY_COLOR_DIFFUSE, diffuse) == AI_SUCCESS) {
        material.baseColor = glm::clamp(glm::vec3(diffuse.r, diffuse.g, diffuse.b), 0.0f, 1.0f);
    }
    // 注意：材质参数会在 Scene 中被统一的默认材质覆盖，
    // 这样 OBJ/3DS/STL 三种格式的同一模型在画面中保持一致外观。
    return material;
}

}  // namespace

namespace AssimpImporter {

std::string formatName(const std::string& path) {
    std::string ext = std::filesystem::path(path).extension().string();
    if (!ext.empty() && ext.front() == '.') {
        ext.erase(ext.begin());
    }
    std::transform(ext.begin(), ext.end(), ext.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return ext.empty() ? "UNKNOWN" : ext;
}

bool import(const std::string& path, ModelData& out, std::string& error) {
    out = ModelData{};
    error.clear();

    Assimp::Importer importer;
    // 只保留三角形图元，其余图元在 SortByPType 阶段直接丢弃。
    importer.SetPropertyInteger(AI_CONFIG_PP_SBP_REMOVE, aiPrimitiveType_POINT | aiPrimitiveType_LINE);

    unsigned int flags =
        aiProcess_Triangulate |              // 多边形统一三角化
        aiProcess_SortByPType |              // 拆分图元类型，便于过滤非三角形
        aiProcess_JoinIdenticalVertices |    // 合并重复顶点（STL 的每个三角形顶点都会重复）
        aiProcess_GenSmoothNormals |         // 缺失法线时生成平滑法线
        aiProcess_FlipUVs |                  // 统一到 OpenGL 的左下角 UV 原点
        aiProcess_ImproveCacheLocality |     // 重排三角形以提升顶点缓存命中率
        aiProcess_FindInvalidData;           // 清理 NaN 等无效数据

    const std::string ext = formatName(path);
    if (ext == "STL") {
        // STL 文件本身不保存顶点法线；导入器给出的只是每个面片的硬边法线。
        // JoinIdenticalVertices 合并顶点后强制重新生成平滑法线，避免头部出现明显棱面。
        flags |= aiProcess_ForceGenNormals;
    }

    const aiScene* scene = importer.ReadFile(path, flags);
    if (scene == nullptr || scene->mRootNode == nullptr) {
        error = "Assimp 无法读取模型 " + path + ": " + importer.GetErrorString();
        return false;
    }
    if ((scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE) != 0 || scene->mNumMeshes == 0) {
        error = "Assimp 导入的模型不完整或没有网格: " + path;
        return false;
    }

    walkNode(scene, scene->mRootNode, glm::mat4(1.0f), out);
    out.material = readMaterial(scene);
    out.stats.rawVertices = out.vertices.size();
    out.stats.rawTriangles = out.indices.size() / 3;
    out.stats.formatName = ext;

    if (out.empty()) {
        error = "模型中没有可绘制的三角形: " + path;
        return false;
    }
    return true;
}

}  // namespace AssimpImporter
