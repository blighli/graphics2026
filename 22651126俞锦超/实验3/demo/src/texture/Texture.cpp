#include "texture/Texture.h"

#include "texture/ImageLoader.h"

#include <algorithm>
#include <vector>

Texture::~Texture() {
    release();
}

Texture::Texture(Texture&& other) noexcept
    : mId(other.mId), mWidth(other.mWidth), mHeight(other.mHeight) {
    other.mId = 0;
    other.mWidth = 0;
    other.mHeight = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        release();
        mId = other.mId;
        mWidth = other.mWidth;
        mHeight = other.mHeight;
        other.mId = 0;
        other.mWidth = 0;
        other.mHeight = 0;
    }
    return *this;
}

void Texture::release() {
    if (mId != 0) {
        glDeleteTextures(1, &mId);
        mId = 0;
    }
    mWidth = 0;
    mHeight = 0;
}

bool Texture::loadFromFile(const std::string& path, bool repeat, std::string& error) {
    Image image;
    if (!ImageLoader::loadPNG(path, image, error)) {
        return false;
    }

    // PNG 自上而下存储，OpenGL 纹理原点在左下角，这里翻转行序。
    const size_t rowBytes = static_cast<size_t>(image.width) * 4;
    std::vector<unsigned char> flipped(rowBytes * image.height);
    for (int y = 0; y < image.height; ++y) {
        const unsigned char* src = image.pixels.data() + static_cast<size_t>(y) * rowBytes;
        unsigned char* dst = flipped.data() + static_cast<size_t>(image.height - 1 - y) * rowBytes;
        std::copy(src, src + rowBytes, dst);
    }

    release();
    glGenTextures(1, &mId);
    glBindTexture(GL_TEXTURE_2D, mId);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    // 以 sRGB 格式上传，采样时硬件自动转换到线性空间，
    // 这样 G-buffer 里的反照率与光照计算都在同一线性空间进行。
    glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, image.width, image.height, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, flipped.data());
    // 生成完整 mipmap 链：远处地面像素覆盖多个纹素时采样更低分辨率的预滤波层级，
    // 这是消除远处细网格线摩尔纹 / 闪烁（走样）的关键。
    glGenerateMipmap(GL_TEXTURE_2D);

    const GLint wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // 斜视角下的地面使用各向异性过滤，减少远处模糊。
    if (GLEW_EXT_texture_filter_anisotropic != 0) {
        GLfloat maxAniso = 1.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &maxAniso);
        // 地面以很斜的角度延伸到远处，各向异性过滤保留更多细节方向上的 mip 采样质量。
        glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_MAX_ANISOTROPY_EXT, std::min(maxAniso, 16.0f));
    }

    glBindTexture(GL_TEXTURE_2D, 0);
    mWidth = image.width;
    mHeight = image.height;
    return true;
}

void Texture::bind(GLenum textureUnit) const {
    glActiveTexture(textureUnit);
    glBindTexture(GL_TEXTURE_2D, mId);
}
