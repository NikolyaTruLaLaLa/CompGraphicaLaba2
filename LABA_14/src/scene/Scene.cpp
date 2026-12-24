#include "scene/Scene.h"

#include <glm/gtc/matrix_transform.hpp>

namespace scene {

glm::mat4 Object::transform() const {
    glm::mat4 matrix = glm::translate(glm::mat4(1.0f), position);
    matrix = glm::rotate(matrix, glm::radians(yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
    matrix = glm::scale(matrix, glm::vec3(scale));
    return matrix;
}

gfx::GpuModel& Scene::addModel(const gfx::Model& model) {
    models_.push_back(std::make_unique<gfx::GpuModel>(gfx::uploadModel(model)));
    return *models_.back();
}

Object& Scene::addObject(std::string name, const gfx::GpuModel& model,
                         const glm::vec3& position, float yawDegrees, float scale,
                         gfx::LightingModel lighting) {
    objects_.push_back(Object{std::move(name), &model, position, yawDegrees, scale, true,
                              lighting, glm::vec3(1.0f)});
    return objects_.back();
}

std::size_t Scene::triangleCount() const {
    std::size_t count = 0;
    for (const std::unique_ptr<gfx::GpuModel>& model : models_) {
        for (const gfx::GpuPart& part : model->parts) {
            count += static_cast<std::size_t>(part.mesh.indexCount()) / 3;
        }
    }
    return count;
}

} // namespace scene
