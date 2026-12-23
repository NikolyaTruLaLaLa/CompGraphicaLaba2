#pragma once

#include "gfx/Mesh.h"
#include "gfx/ObjLoader.h"

#include <string>
#include <vector>

namespace gfx {

struct GpuPart {
    Mesh mesh;
    Material material;
};

// Uploaded model: one GPU mesh per material of the source OBJ.
struct GpuModel {
    std::string name;
    std::vector<GpuPart> parts;
    glm::vec3 boundsMin{0.0f};
    glm::vec3 boundsMax{0.0f};
};

GpuModel uploadModel(const Model& model);

} // namespace gfx
