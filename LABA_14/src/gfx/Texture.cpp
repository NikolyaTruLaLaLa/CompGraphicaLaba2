#include "gfx/Texture.h"

#include "gfx/Image.h"

#include <utility>

namespace gfx {
namespace {

GLint internalFormatFor(int channels, bool srgb) {
    if (srgb) {
        return channels == 4 ? GL_SRGB8_ALPHA8 : GL_SRGB8;
    }
    return channels == 4 ? GL_RGBA8 : GL_RGB8;
}

GLenum formatFor(int channels) {
    return channels == 4 ? GL_RGBA : GL_RGB;
}

void applyParameters(bool mipmaps) {
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
                    mipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
}

} // namespace

Texture Texture::fromFile(const std::filesystem::path& path, bool srgb, bool flipVertically,
                          bool mipmaps) {
    const Image image = loadImage(path, flipVertically, 0);
    return fromImage(image, srgb, mipmaps);
}

Texture Texture::fromImage(const Image& image, bool srgb, bool mipmaps) {
    if (image.width <= 0 || image.height <= 0 || image.channels < 3) {
        return {};
    }

    Texture texture;
    texture.width_ = image.width;
    texture.height_ = image.height;

    glGenTextures(1, &texture.id_);
    glBindTexture(GL_TEXTURE_2D, texture.id_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_2D, 0, internalFormatFor(image.channels, srgb), image.width,
                 image.height, 0, formatFor(image.channels), GL_UNSIGNED_BYTE,
                 image.pixels.data());

    if (mipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
    }
    applyParameters(mipmaps);

    glBindTexture(GL_TEXTURE_2D, 0);
    return texture;
}

Texture::~Texture() {
    release();
}

void Texture::release() {
    if (id_ != 0) {
        glDeleteTextures(1, &id_);
        id_ = 0;
    }
    width_ = 0;
    height_ = 0;
}

Texture::Texture(Texture&& other) noexcept
    : id_(other.id_), width_(other.width_), height_(other.height_) {
    other.id_ = 0;
    other.width_ = 0;
    other.height_ = 0;
}

Texture& Texture::operator=(Texture&& other) noexcept {
    if (this != &other) {
        release();
        id_ = other.id_;
        width_ = other.width_;
        height_ = other.height_;
        other.id_ = 0;
        other.width_ = 0;
        other.height_ = 0;
    }
    return *this;
}

void Texture::bind(int unit) const {
    glActiveTexture(GL_TEXTURE0 + static_cast<GLenum>(unit));
    glBindTexture(GL_TEXTURE_2D, id_);
}

} // namespace gfx
