#include "gfx/TextRenderer.h"

#include "gfx/Image.h"

#include <cstddef>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace gfx {
namespace {

struct TextVertex {
    glm::vec2 position;
    glm::vec2 uv;
};

std::vector<char32_t> decodeUtf8(std::string_view text) {
    std::vector<char32_t> result;
    result.reserve(text.size());

    std::size_t i = 0;
    while (i < text.size()) {
        const auto lead = static_cast<unsigned char>(text[i]);
        char32_t codepoint = 0;
        int extra = 0;

        if (lead < 0x80) {
            codepoint = lead;
        } else if ((lead & 0xE0) == 0xC0) {
            codepoint = lead & 0x1F;
            extra = 1;
        } else if ((lead & 0xF0) == 0xE0) {
            codepoint = lead & 0x0F;
            extra = 2;
        } else if ((lead & 0xF8) == 0xF0) {
            codepoint = lead & 0x07;
            extra = 3;
        } else {
            ++i;
            continue;
        }

        if (i + static_cast<std::size_t>(extra) >= text.size()) {
            break;
        }

        bool valid = true;
        for (int k = 1; k <= extra; ++k) {
            const auto byte = static_cast<unsigned char>(text[i + static_cast<std::size_t>(k)]);
            if ((byte & 0xC0) != 0x80) {
                valid = false;
                break;
            }
            codepoint = (codepoint << 6) | (byte & 0x3F);
        }

        if (valid) {
            result.push_back(codepoint);
            i += static_cast<std::size_t>(extra) + 1;
        } else {
            ++i;
        }
    }

    return result;
}

} // namespace

TextRenderer::TextRenderer(const std::filesystem::path& atlasPng,
                           const std::filesystem::path& atlasMeta,
                           const std::filesystem::path& vertexShader,
                           const std::filesystem::path& fragmentShader)
    : shader_(vertexShader, fragmentShader) {
    loadAtlas(atlasPng, atlasMeta);

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(TextVertex),
                          reinterpret_cast<const void*>(offsetof(TextVertex, position)));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(TextVertex),
                          reinterpret_cast<const void*>(offsetof(TextVertex, uv)));
    glBindVertexArray(0);
}

TextRenderer::~TextRenderer() {
    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
    }
    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
    }
}

void TextRenderer::loadAtlas(const std::filesystem::path& png,
                             const std::filesystem::path& meta) {
    std::ifstream file(meta);
    if (!file) {
        throw std::runtime_error("Cannot open font atlas: " + meta.string());
    }

    std::string characters;
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        const auto equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const std::string key = line.substr(0, equals);
        const std::string value = line.substr(equals + 1);

        if (key == "font_px") {
            fontPx_ = std::stoi(value);
        } else if (key == "cell_w") {
            cellW_ = std::stoi(value);
        } else if (key == "cell_h") {
            cellH_ = std::stoi(value);
        } else if (key == "ascent") {
            ascent_ = std::stoi(value);
        } else if (key == "columns") {
            columns_ = std::stoi(value);
        } else if (key == "chars") {
            characters = value;
        }
    }

    // The atlas is loaded flipped so the top of the image ends up at v = 1.
    atlas_ = Texture::fromImage(loadImage(png, true, 4), false, false);
    atlasWidth_ = atlas_.width();
    atlasHeight_ = atlas_.height();

    const std::vector<char32_t> codepoints = decodeUtf8(characters);
    for (std::size_t index = 0; index < codepoints.size(); ++index) {
        const int column = static_cast<int>(index) % columns_;
        const int row = static_cast<int>(index) / columns_;

        Glyph glyph;
        const float u0 = static_cast<float>(column * cellW_) / static_cast<float>(atlasWidth_);
        const float u1 = static_cast<float>((column + 1) * cellW_) / static_cast<float>(atlasWidth_);
        const float v1 = 1.0f - static_cast<float>(row * cellH_) / static_cast<float>(atlasHeight_);
        const float v0 = 1.0f - static_cast<float>((row + 1) * cellH_) /
                                  static_cast<float>(atlasHeight_);
        glyph.uv0 = {u0, v0};
        glyph.uv1 = {u1, v1};
        glyphs_.emplace(codepoints[index], glyph);
    }
}

float TextRenderer::lineHeight(float pixelHeight) const {
    return static_cast<float>(cellH_) * (pixelHeight / static_cast<float>(fontPx_));
}

void TextRenderer::draw(int viewportWidth, int viewportHeight, float x, float y,
                        float pixelHeight, const glm::vec4& color, std::string_view utf8) {
    const float scale = pixelHeight / static_cast<float>(fontPx_);
    const float advance = static_cast<float>(cellW_) * scale;
    const float height = static_cast<float>(cellH_) * scale;

    std::vector<TextVertex> vertices;
    vertices.reserve(utf8.size() * 6);

    float penX = x;
    for (const char32_t codepoint : decodeUtf8(utf8)) {
        if (codepoint == U' ') {
            penX += advance;
            continue;
        }

        const auto it = glyphs_.find(codepoint);
        if (it == glyphs_.end()) {
            penX += advance;
            continue;
        }

        const Glyph& glyph = it->second;
        const float left = penX;
        const float right = penX + advance;
        const float top = y;
        const float bottom = y + height;

        const TextVertex tl{{left, top}, {glyph.uv0.x, glyph.uv1.y}};
        const TextVertex tr{{right, top}, {glyph.uv1.x, glyph.uv1.y}};
        const TextVertex br{{right, bottom}, {glyph.uv1.x, glyph.uv0.y}};
        const TextVertex bl{{left, bottom}, {glyph.uv0.x, glyph.uv0.y}};

        vertices.push_back(tl);
        vertices.push_back(tr);
        vertices.push_back(br);
        vertices.push_back(tl);
        vertices.push_back(br);
        vertices.push_back(bl);

        penX += advance;
    }

    if (vertices.empty()) {
        return;
    }

    shader_.use();
    shader_.setVec2("uViewport", {static_cast<float>(viewportWidth),
                                  static_cast<float>(viewportHeight)});
    shader_.setVec4("uColor", color);
    shader_.setInt("uAtlas", 0);
    atlas_.bind(0);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(TextVertex)),
                 vertices.data(), GL_DYNAMIC_DRAW);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size()));
    glBindVertexArray(0);
}

} // namespace gfx
