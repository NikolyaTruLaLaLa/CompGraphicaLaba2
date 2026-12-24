#pragma once

#include "gfx/GpuModel.h"
#include "gfx/Lighting.h"
#include "gfx/ObjLoader.h"

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <glm/glm.hpp>

namespace scene {

struct Object {
    std::string name;
    const gfx::GpuModel* model = nullptr;
    glm::vec3 position{0.0f};
    float yawDegrees = 0.0f;
    float scale = 1.0f;
    bool visible = true;
    gfx::LightingModel lighting = gfx::LightingModel::Phong;
    glm::vec3 tint{1.0f};

    glm::mat4 transform() const;
};

class Scene {
public:
    gfx::GpuModel& addModel(const gfx::Model& model);
    Object& addObject(std::string name, const gfx::GpuModel& model, const glm::vec3& position,
                      float yawDegrees = 0.0f, float scale = 1.0f,
                      gfx::LightingModel lighting = gfx::LightingModel::Phong);
    void addLight(gfx::Light light) { lights_.push_back(std::move(light)); }

    std::vector<Object>& objects() { return objects_; }
    const std::vector<Object>& objects() const { return objects_; }
    std::vector<gfx::Light>& lights() { return lights_; }
    const std::vector<gfx::Light>& lights() const { return lights_; }

    std::size_t triangleCount() const;

private:
    std::vector<std::unique_ptr<gfx::GpuModel>> models_;
    std::vector<Object> objects_;
    std::vector<gfx::Light> lights_;
};

} // namespace scene
