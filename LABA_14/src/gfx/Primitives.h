#pragma once

#include "gfx/Mesh.h"

#include <cstdint>
#include <vector>

#include <glm/glm.hpp>

namespace gfx {

// CPU-side mesh data, ready for Mesh(vertices, indices).
struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
};

// Horizontal plane on y = 0, centred at the origin, normal +Y.
MeshData makePlane(float width, float depth, float uvTiles = 1.0f);

// Axis-aligned box centred at the origin.
MeshData makeBox(const glm::vec3& size);

} // namespace gfx
