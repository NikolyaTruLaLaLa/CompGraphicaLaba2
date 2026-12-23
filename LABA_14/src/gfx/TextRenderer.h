#pragma once

#include "gfx/GLCommon.h"
#include "gfx/Shader.h"
#include "gfx/Texture.h"

#include <filesystem>
#include <string>
#include <string_view>
#include <unordered_map>

#include <glm/glm.hpp>

namespace gfx {

// Draws UTF-8 text from a baked bitmap atlas (see tools/gen_font_atlas.py).
// Coordinates are framebuffer pixels with the origin at the top-left.
class TextRenderer {
public:
    TextRenderer(const std::filesystem::path& atlasPng, const std::filesystem::path& atlasMeta,
                 const std::filesystem::path& vertexShader,
                 const std::filesystem::path& fragmentShader);
    ~TextRenderer();

    TextRenderer(const TextRenderer&) = delete;
    TextRenderer& operator=(const TextRenderer&) = delete;

    void draw(int viewportWidth, int viewportHeight, float x, float y, float pixelHeight,
              const glm::vec4& color, std::string_view utf8);

    float lineHeight(float pixelHeight) const;

private:
    struct Glyph {
        glm::vec2 uv0{0.0f};
        glm::vec2 uv1{0.0f};
    };

    void loadAtlas(const std::filesystem::path& png, const std::filesystem::path& meta);

    Shader shader_;
    Texture atlas_;
    GLuint vao_ = 0;
    GLuint vbo_ = 0;

    int atlasWidth_ = 0;
    int atlasHeight_ = 0;
    int fontPx_ = 40;
    int cellW_ = 22;
    int cellH_ = 52;
    int ascent_ = 36;
    int columns_ = 20;

    std::unordered_map<char32_t, Glyph> glyphs_;
};

} // namespace gfx
