#include "gfx/Primitives.h"

#include <array>

namespace gfx {

MeshData makePlane(float width, float depth, float uvTiles) {
    const float hx = width * 0.5f;
    const float hz = depth * 0.5f;

    MeshData mesh;
    mesh.vertices = {
        {{-hx, 0.0f, -hz}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},
        {{hx, 0.0f, -hz}, {0.0f, 1.0f, 0.0f}, {uvTiles, 0.0f}},
        {{hx, 0.0f, hz}, {0.0f, 1.0f, 0.0f}, {uvTiles, uvTiles}},
        {{-hx, 0.0f, hz}, {0.0f, 1.0f, 0.0f}, {0.0f, uvTiles}},
    };
    mesh.indices = {0, 3, 2, 0, 2, 1};
    return mesh;
}

namespace {

void addFace(MeshData& mesh, const glm::vec3& center, const glm::vec3& u, const glm::vec3& v,
             const glm::vec3& normal) {
    const auto base = static_cast<std::uint32_t>(mesh.vertices.size());

    const glm::vec3 p0 = center - u - v;
    const glm::vec3 p1 = center + u - v;
    const glm::vec3 p2 = center + u + v;
    const glm::vec3 p3 = center - u + v;

    mesh.vertices.push_back({p0, normal, {0.0f, 1.0f}});
    mesh.vertices.push_back({p1, normal, {1.0f, 1.0f}});
    mesh.vertices.push_back({p2, normal, {1.0f, 0.0f}});
    mesh.vertices.push_back({p3, normal, {0.0f, 0.0f}});

    mesh.indices.insert(mesh.indices.end(),
                        {base, base + 1, base + 2, base, base + 2, base + 3});
}

} // namespace

MeshData makeBox(const glm::vec3& size) {
    const glm::vec3 h = size * 0.5f;

    MeshData mesh;
    mesh.vertices.reserve(24);
    mesh.indices.reserve(36);

    addFace(mesh, {h.x, 0, 0}, {0, 0, -h.z}, {0, h.y, 0}, {1, 0, 0});
    addFace(mesh, {-h.x, 0, 0}, {0, 0, h.z}, {0, h.y, 0}, {-1, 0, 0});
    addFace(mesh, {0, h.y, 0}, {h.x, 0, 0}, {0, 0, -h.z}, {0, 1, 0});
    addFace(mesh, {0, -h.y, 0}, {h.x, 0, 0}, {0, 0, h.z}, {0, -1, 0});
    addFace(mesh, {0, 0, h.z}, {h.x, 0, 0}, {0, h.y, 0}, {0, 0, 1});
    addFace(mesh, {0, 0, -h.z}, {-h.x, 0, 0}, {0, h.y, 0}, {0, 0, -1});

    return mesh;
}

} // namespace gfx
