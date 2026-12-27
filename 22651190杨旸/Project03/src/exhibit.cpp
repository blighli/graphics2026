#include "exhibit.hpp"
#include "material.hpp"
#include <glad/gl.h>
#include <stb_image.h>
#include <glm/gtc/matrix_transform.hpp>
#include <array>
#include <limits>
#include <iostream>
#include <stdexcept>

Image::Image(const fs::path& path) : pixels(nullptr, stbi_image_free) {
    stbi_set_flip_vertically_on_load(true);
    pixels.reset(stbi_load(path.u8string().c_str(), &width, &height, nullptr, 4));
    if (!pixels) throw std::runtime_error(path.u8string() + " 解码失败 " + (stbi_failure_reason()?stbi_failure_reason():""));
}

struct Batch {
    GLuint vao = 0, buffer = 0, ebo = 0;
    GLsizei count = 0;
    bool hasImage = false;
    Material material;
    std::shared_ptr<Texture> texture;
    std::string name;
    Batch() = default;
    Batch(const Batch&) = delete;
    Batch& operator=(const Batch&) = delete;
    void upload(const std::string& key, const Material& m) {
        name = key;
        material.kd = m.kd;
        material.ks = m.ks;
        material.ns = m.ns;
        // UV 接缝和硬边处必须保留不同的顶点。
        std::map<std::array<float,8>, GLuint> ids;
        std::vector<Vertex> vertices;
        std::vector<GLuint> indices;
        if(m.vertices.size()>size_t(std::numeric_limits<GLsizei>::max()))
            throw std::runtime_error("网格索引过多 "+key);
        indices.reserve(m.vertices.size());
        for (const auto& v : m.vertices) {
            auto p = v.position, n = v.normal;
            auto entry = ids.emplace(std::array<float,8>{p.x,p.y,p.z,n.x,n.y,n.z,v.uv.x,v.uv.y},
                                     GLuint(vertices.size()));
            if (entry.second) vertices.push_back(v);
            indices.push_back(entry.first->second);
        }
        count = GLsizei(indices.size());
        glGenBuffers(1, &ebo);
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, count*sizeof(GLuint), indices.data(), GL_STATIC_DRAW);
        glGenBuffers(1, &buffer);
        glBindBuffer(GL_ARRAY_BUFFER, buffer);
        glBufferData(GL_ARRAY_BUFFER, vertices.size()*sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
        auto attribute = [](GLuint index, int size, size_t offset) {
            glEnableVertexAttribArray(index);
            glVertexAttribPointer(index, size, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                                  reinterpret_cast<void*>(offset));
        };
        attribute(0, 3, offsetof(Vertex, position));
        attribute(1, 3, offsetof(Vertex, normal));
        attribute(2, 2, offsetof(Vertex, uv));
        hasImage = !m.texture.empty();
        texture = textureFor(m.texture);
    }
    ~Batch() {
        glDeleteVertexArrays(1, &vao);
        glDeleteBuffers(1, &buffer);
        glDeleteBuffers(1, &ebo);
    }
};

Exhibit::~Exhibit() = default;
Exhibit::Exhibit(int number, std::string cn, std::string en, std::string category,
                 fs::path file, float horizontal, float vertical, float size)
    : id(number), chinese(cn), english(en), type(category), path(file),
      yaw(horizontal), pitch(vertical), scale(size) {
    auto model = loadModel(path);
    low = model.low;
    high = model.high;
    auto center = (low + high)*.5f;
    float radius = 0;
    for (const auto& [key, part] : model.parts) {
        if (part.vertices.empty()) continue;
        for (const auto& v : part.vertices) {
            radius = std::max(radius, glm::length(v.position-center));
            if(key.rfind("Silk",0)==0) {
                silkMin=glm::min(silkMin,v.position);
                silkMax=glm::max(silkMax,v.position);
            }
        }
        auto batch = std::make_unique<Batch>();
        batch->upload(key, part);
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("上传失败 " + key);
        batches.push_back(std::move(batch));
    }
    // 先把包围盒中心移到原点，再按实际顶点半径等比缩放，原始尺寸仍保存在 low/high。
    if(!(radius>0) || !std::isfinite(radius)) throw std::runtime_error("无效模型半径 "+path.u8string());
    if(type=="silk" && (silkMax.x<=silkMin.x || silkMax.y<=silkMin.y))
        throw std::runtime_error("未找到有效的 Silk 画芯 "+path.u8string());
    transform = glm::translate(glm::scale(glm::mat4(1), glm::vec3(1/radius)), -center);
    if(type=="silk") {
        silkMin=(silkMin-center)/radius;
        silkMax=(silkMax-center)/radius;
    }
    // 镈钟原始 OBJ 的吊钮沿 +Z，转换到场景的 +Y。
    if (type=="bronze") transform = glm::rotate(glm::mat4(1),glm::radians(-90.f),{1,0,0}) * transform;
    std::cout << "GPU " << chinese << " batches=" << batches.size() << '\n';
}

void Exhibit::draw(unsigned program, bool verify) const {
    glActiveTexture(GL_TEXTURE0);
    GLint flag = glGetUniformLocation(program, "textured");
    for (const auto& b : batches) {
        applyMaterial(program, b->name, b->material);
        glUniform1i(flag, b->hasImage);
        glBindTexture(GL_TEXTURE_2D, b->texture->id);
        glBindVertexArray(b->vao);
        if (verify) {
            if(flag<0) throw std::runtime_error("缺少 textured uniform");
            GLint bound, textured;
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &bound);
            glGetUniformiv(program, flag, &textured);
            if (!glIsTexture(b->texture->id) || GLuint(bound) != b->texture->id || textured != b->hasImage ||
                !glIsBuffer(b->ebo) || !glIsBuffer(b->buffer) || !glIsVertexArray(b->vao))
                throw std::runtime_error("GPU 状态异常 " + b->name);
        }
        glDrawElements(GL_TRIANGLES, b->count, GL_UNSIGNED_INT, nullptr);
    }
}

Gallery::Gallery() {
    auto root = fs::u8path(RESOURCE_ROOT)/"assets/models";
    items.push_back(std::make_unique<Exhibit>(1,"青铜镈钟","Bronze Bo Bell",
        "bronze",root/"BronzeBell/BMBronzeBoBell02.obj",-.18f,.08f,1.05f));
    items.push_back(std::make_unique<Exhibit>(2,"北宋·千里江山图","A Thousand Li of Rivers and Mountains",
        "silk",root/"Jiangshan/Jiangshan.obj",0,0,1));
    items.push_back(std::make_unique<Exhibit>(3,"元代·青花狮首耳罐","Jar with Lion-Head Handles",
        "porcelain",root/"YuanJar/YuanJar.obj",-.22f,.16f,1.05f));
}

void Gallery::toggleScroll() {
    if (index != 1) return;
    const auto& local = *items[1];
    if (!fullScroll)
        fullScroll = std::make_unique<Exhibit>(2,local.chinese,local.english,local.type,
            local.path.parent_path()/"Complete.obj",0,0,1);
    complete = !complete;
}

std::string Gallery::title() const {
    std::string suffix = index == 1 ? (complete ? " · 完整长卷" : " · 局部鉴赏") : "";
    return "观物 · 0" + std::to_string(current().id) + " " + current().chinese + suffix;
}

void Gallery::step(int delta) {
    int n = int(items.size());
    index = (index + delta + n)%n;
    angle = 0;
}

void Gallery::advance(double seconds) {
    if (running()) angle = std::fmod(angle + float(seconds)*glm::radians(10.f), glm::radians(360.f));
}

void Exhibit::drawDepth() const {
    for (const auto& b:batches) {
        glBindVertexArray(b->vao);
        glDrawElements(GL_TRIANGLES,b->count,GL_UNSIGNED_INT,nullptr);
    }
}
