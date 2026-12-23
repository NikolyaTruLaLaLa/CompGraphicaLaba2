#pragma once

#include "gfx/GLCommon.h"

#include <filesystem>

namespace gfx {

struct Image;

// Owns one 2D GL texture.
class Texture {
public:
    Texture() = default;
    ~Texture();

    Texture(Texture&& other) noexcept;
    Texture& operator=(Texture&& other) noexcept;
    Texture(const Texture&) = delete;
    Texture& operator=(const Texture&) = delete;

    // Decodes an image file and uploads it. srgb marks color textures that
    // should be linearised by the hardware; flip is right for OBJ UVs.
    static Texture fromFile(const std::filesystem::path& path, bool srgb = false,
                            bool flipVertically = true, bool mipmaps = true);

    static Texture fromImage(const Image& image, bool srgb = false, bool mipmaps = true);

    void bind(int unit) const;
    GLuint id() const { return id_; }
    int width() const { return width_; }
    int height() const { return height_; }

private:
    void release();

    GLuint id_ = 0;
    int width_ = 0;
    int height_ = 0;
};

} // namespace gfx
