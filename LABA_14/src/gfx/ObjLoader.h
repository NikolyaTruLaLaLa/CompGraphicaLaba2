#pragma once

#include "gfx/Mesh.h"
#include "gfx/Texture.h"

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

#include <glm/glm.hpp>

namespace gfx {

struct Material {
    std::string name;
    glm::vec3 diffuse{0.85f};
    glm::vec3 specular{0.10f};
    glm::vec3 emissive{0.0f};
    float shininess = 32.0f;
    float opacity = 1.0f;
    const Texture* albedo = nullptr;
};

struct SubMesh {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    Material material;
};

struct Model {
    std::string name;
    std::vector<SubMesh> parts;
    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
};

// Owns textures by canonical path, so several models can share a texture.
class TextureCache {
public:
    const Texture* load(const std::filesystem::path& path, bool srgb = true);

private:
    std::unordered_map<std::string, std::unique_ptr<Texture>> textures_;
};

// Parses OBJ + MTL: v/vt/vn, polygons, negative indices, usemtl, map_Kd.
// Missing normals are generated as area-weighted smooth normals.
Model loadObj(const std::filesystem::path& path, TextureCache& textures);

} // namespace gfx
