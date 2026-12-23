#pragma once

#include "gfx/GLCommon.h"

#include <cstdint>
#include <span>

#include <glm/glm.hpp>

namespace gfx {

struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    glm::vec2 uv{0.0f};
};

// Indexed triangle mesh with a fixed vertex layout: position, normal, uv.
class Mesh {
public:
    Mesh() = default;
    Mesh(std::span<const Vertex> vertices, std::span<const std::uint32_t> indices);
    ~Mesh();

    Mesh(Mesh&& other) noexcept;
    Mesh& operator=(Mesh&& other) noexcept;
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    void draw() const;
    GLsizei indexCount() const { return indexCount_; }

private:
    void release();

    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
};

} // namespace gfx
