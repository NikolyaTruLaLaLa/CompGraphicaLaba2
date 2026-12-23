#include "gfx/GpuModel.h"

#include <span>
#include <utility>

namespace gfx {

GpuModel uploadModel(const Model& model) {
    GpuModel gpu;
    gpu.name = model.name;
    gpu.boundsMin = model.boundsMin;
    gpu.boundsMax = model.boundsMax;
    gpu.parts.reserve(model.parts.size());

    for (const SubMesh& part : model.parts) {
        GpuPart uploaded;
        uploaded.mesh = Mesh(std::span<const Vertex>(part.vertices.data(), part.vertices.size()),
                             std::span<const std::uint32_t>(part.indices.data(),
                                                            part.indices.size()));
        uploaded.material = part.material;
        gpu.parts.push_back(std::move(uploaded));
    }

    return gpu;
}

} // namespace gfx
