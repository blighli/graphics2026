#include "material.hpp"
#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>
#include <stb_image.h>
#include <iostream>
#include <stdexcept>

Texture::~Texture() { glDeleteTextures(1, &id); }

std::shared_ptr<Texture> textureFor(const fs::path& file) {
    // 两版画卷共享 04、05；缓存不延长纹理在 GL 上下文中的寿命。
    static std::map<fs::path,std::weak_ptr<Texture>> cache;
    if (auto existing = cache[file].lock()) return existing;
    auto result = std::make_shared<Texture>();
    glGenTextures(1,&result->id);
    glBindTexture(GL_TEXTURE_2D,result->id);
    if (file.empty()) {
        const GLubyte white[] = {255,255,255,255};
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,1,1,0,GL_RGBA,GL_UNSIGNED_BYTE,white);
    } else {
        Image image(file);
        GLint limit;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE,&limit);
        if(limit<=0) throw std::runtime_error("无法读取 GPU 纹理尺寸上限");
        // 缩小仅在显卡上限不足时发生，磁盘文件保持原样。
        while (image.width > limit || image.height > limit) {
            int w = std::max(1,image.width/2), h = std::max(1,image.height/2);
            auto data = image.pixels.get();
            for (int y=0; y<h; ++y) for (int x=0; x<w; ++x)
                for (int c=0; c<4; ++c) {
                    size_t i = 4*(size_t(2*y)*image.width+2*x)+c;
                    int dx = image.width>1 ? 4 : 0, dy = image.height>1 ? 4*image.width : 0;
                    data[4*(y*w+x)+c] = (data[i]+data[i+dx]+data[i+dy]+data[i+dx+dy]+2)/4;
                }
            image.width=w;
            image.height=h;
        }
        glTexImage2D(GL_TEXTURE_2D,0,GL_SRGB8_ALPHA8,image.width,image.height,0,
                     GL_RGBA,GL_UNSIGNED_BYTE,image.pixels.get());
        std::cout << "GPU " << file.filename() << " " << image.width << "x" << image.height << '\n';
    }
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glGenerateMipmap(GL_TEXTURE_2D);
    if (glGetError()!=GL_NO_ERROR) throw std::runtime_error("纹理上传失败 "+file.u8string());
    cache[file]=result;
    return result;
}

void applyMaterial(unsigned program, const std::string& name, const Material& m) {
    // x 为环境光，y 为直接光权重。扫描底色已有明暗，限制二次光照。
    glm::vec2 light(.24f,.74f);
    glm::vec3 ks=m.ks*.45f;
    float ns=m.ns;
    if (name.find("BMBronze")==0) {
        light={.20f,.80f}; ks={.024f,.022f,.018f}; ns=18;
    } else if (name.find("Silk")==0) {
        light={.28f,.72f}; ks=glm::vec3(0);
    } else if (name=="Porcelain") {
        light={.18f,.82f}; ks=glm::vec3(.205f); ns=165;
    }
    auto loc=[&](const char* key){return glGetUniformLocation(program,key);};
    glUniform2fv(loc("weights"),1,glm::value_ptr(light));
    glUniform3fv(loc("kd"),1,glm::value_ptr(m.kd));
    glUniform3fv(loc("ks"),1,glm::value_ptr(ks));
    glUniform1f(loc("ns"),ns);
}
