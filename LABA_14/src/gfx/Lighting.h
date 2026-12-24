#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include <glm/glm.hpp>

namespace core {
class Window;
}

namespace gfx {

class Shader;

// Per-object lighting model, implemented in assets/shaders/lit.frag.
enum class LightingModel { Phong = 0, Toon = 1, Rim = 2 };

inline const char* lightingModelName(LightingModel model) {
    switch (model) {
    case LightingModel::Phong: return "Phong";
    case LightingModel::Toon: return "Toon";
    case LightingModel::Rim: return "Rim";
    }
    return "?";
}

enum class LightType { Directional = 0, Point = 1, Spot = 2 };

const char* lightTypeName(LightType type);

struct Light {
    std::string id;
    std::string name;
    LightType type = LightType::Directional;
    glm::vec3 position{0.0f};
    glm::vec3 direction{0.0f, 0.0f, -1.0f};
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
    float kc = 1.0f;
    float kl = 0.09f;
    float kq = 0.032f;
    float innerDegrees = 18.0f;
    float outerDegrees = 30.0f;
    bool enabled = true;
};

glm::vec3 normalized(const glm::vec3& value);
float cosDegrees(float degrees);

class Lighting {
public:
    static constexpr int kMaxLights = 8;

    std::size_t selected() const { return selected_; }
    void select(std::size_t index, std::size_t lightCount);
    void toggle(std::vector<Light>& lights);

    void update(const core::Window& window, std::vector<Light>& lights, float delta);

    void upload(Shader& shader, const std::vector<Light>& lights, const glm::vec3& cameraPosition, int debugMode) const;

private:
    std::size_t selected_ = 0;
};

}
