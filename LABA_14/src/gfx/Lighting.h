#pragma once

#include <cmath>
#include <string>

#include <glm/glm.hpp>

namespace gfx {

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

inline const char* lightTypeName(LightType type) {
    switch (type) {
    case LightType::Directional: return "направленный";
    case LightType::Point: return "точечный";
    case LightType::Spot: return "прожектор";
    }
    return "?";
}

// One scene light. direction is the direction the light travels.
struct Light {
    std::string id;   // "moon", "screen", "lamp" for command line tools
    std::string name; // human readable name for the HUD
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

inline glm::vec3 normalized(const glm::vec3& value) {
    const float length = glm::length(value);
    return length > 1e-6f ? value / length : glm::vec3(0.0f, 0.0f, -1.0f);
}

inline float cosDegrees(float degrees) {
    return std::cos(glm::radians(degrees));
}

} // namespace gfx
