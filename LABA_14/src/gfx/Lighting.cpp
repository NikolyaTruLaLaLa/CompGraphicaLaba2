#include "gfx/Lighting.h"

#include "gfx/Shader.h"
#include "platform/Window.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace gfx {
namespace {

void rotateDirection(glm::vec3& direction, float yawDegrees, float pitchDegrees) {
    float yaw = std::atan2(direction.x, direction.z);
    float pitch = std::asin(std::clamp(direction.y, -1.0f, 1.0f));

    yaw += glm::radians(yawDegrees);
    pitch = std::clamp(pitch + glm::radians(pitchDegrees), glm::radians(-80.0f), glm::radians(80.0f));

    direction = glm::vec3(std::cos(pitch) * std::sin(yaw), std::sin(pitch), std::cos(pitch) * std::cos(yaw));
}

}

const char* lightTypeName(LightType type) {
    switch (type) {
    case LightType::Directional: return "направленный";
    case LightType::Point: return "точечный";
    case LightType::Spot: return "прожектор";
    }
    return "?";
}

glm::vec3 normalized(const glm::vec3& value) {
    const float length = glm::length(value);
    return length > 1e-6f ? value / length : glm::vec3(0.0f, 0.0f, -1.0f);
}

float cosDegrees(float degrees) {
    return std::cos(glm::radians(degrees));
}

void Lighting::select(std::size_t index, std::size_t lightCount) {
    if (lightCount == 0) {
        selected_ = 0;
        return;
    }
    selected_ = std::min(index, lightCount - 1);
}

void Lighting::toggle(std::vector<Light>& lights) {
    if (selected_ < lights.size()) {
        lights[selected_].enabled = !lights[selected_].enabled;
    }
}

void Lighting::update(const core::Window& window, std::vector<Light>& lights, float delta) {
    if (selected_ >= lights.size()) {
        return;
    }

    Light& light = lights[selected_];
    const float dt = std::min(delta, 0.1f);
    const float moveSpeed = 0.45f * dt;

    if (light.type != LightType::Directional) {
        if (window.isKeyDown(core::Key::A)) light.position.x -= moveSpeed;
        if (window.isKeyDown(core::Key::D)) light.position.x += moveSpeed;
        if (window.isKeyDown(core::Key::W)) light.position.z -= moveSpeed;
        if (window.isKeyDown(core::Key::S)) light.position.z += moveSpeed;
        if (window.isKeyDown(core::Key::R)) light.position.y += moveSpeed;
        if (window.isKeyDown(core::Key::F)) light.position.y -= moveSpeed;
        light.position = glm::clamp(light.position, glm::vec3(-2.5f), glm::vec3(2.5f));
    }

    if (light.type != LightType::Point) {
        if (window.isKeyDown(core::Key::Left)) rotateDirection(light.direction, -70.0f * dt, 0.0f);
        if (window.isKeyDown(core::Key::Right)) rotateDirection(light.direction, 70.0f * dt, 0.0f);
        if (window.isKeyDown(core::Key::Up)) rotateDirection(light.direction, 0.0f, 50.0f * dt);
        if (window.isKeyDown(core::Key::Down)) rotateDirection(light.direction, 0.0f, -50.0f * dt);
    }

    if (window.isKeyDown(core::Key::Hyphen)) {
        light.intensity = std::max(0.0f, light.intensity - 2.5f * dt);
    }
    if (window.isKeyDown(core::Key::Equal)) {
        light.intensity = std::min(50.0f, light.intensity + 2.5f * dt);
    }

    if (light.type == LightType::Spot) {
        if (window.isKeyDown(core::Key::Z)) {
            light.outerDegrees = std::max(6.0f, light.outerDegrees - 30.0f * dt);
        }
        if (window.isKeyDown(core::Key::X)) {
            light.outerDegrees = std::min(80.0f, light.outerDegrees + 30.0f * dt);
        }
        light.innerDegrees = light.outerDegrees * 0.62f;
    }
}

void Lighting::upload(Shader& shader, const std::vector<Light>& lights, const glm::vec3& cameraPosition, int debugMode) const {
    std::array<int, kMaxLights> types{};
    std::array<int, kMaxLights> enabled{};
    std::array<float, kMaxLights> intensities{};
    std::array<float, kMaxLights> kc{};
    std::array<float, kMaxLights> kl{};
    std::array<float, kMaxLights> kq{};
    std::array<float, kMaxLights> innerCos{};
    std::array<float, kMaxLights> outerCos{};
    std::array<glm::vec3, kMaxLights> positions{};
    std::array<glm::vec3, kMaxLights> directions{};
    std::array<glm::vec3, kMaxLights> colors{};

    const std::size_t lightCount = std::min<std::size_t>(lights.size(), kMaxLights);
    for (std::size_t i = 0; i < lightCount; ++i) {
        const Light& source = lights[i];
        types[i] = static_cast<int>(source.type);
        enabled[i] = source.enabled ? 1 : 0;
        intensities[i] = source.intensity;
        kc[i] = source.kc;
        kl[i] = source.kl;
        kq[i] = source.kq;
        innerCos[i] = cosDegrees(std::min(source.innerDegrees, source.outerDegrees - 1.0f));
        outerCos[i] = cosDegrees(source.outerDegrees);
        positions[i] = source.position;
        directions[i] = normalized(source.direction);
        colors[i] = source.color;
    }

    shader.setInt("uLightCount", static_cast<int>(lightCount));
    shader.setIntArray("uLightType", types.data(), kMaxLights);
    shader.setIntArray("uLightEnabled", enabled.data(), kMaxLights);
    shader.setVec3Array("uLightPosition", positions.data(), kMaxLights);
    shader.setVec3Array("uLightDirection", directions.data(), kMaxLights);
    shader.setVec3Array("uLightColor", colors.data(), kMaxLights);
    shader.setFloatArray("uLightIntensity", intensities.data(), kMaxLights);
    shader.setFloatArray("uLightKc", kc.data(), kMaxLights);
    shader.setFloatArray("uLightKl", kl.data(), kMaxLights);
    shader.setFloatArray("uLightKq", kq.data(), kMaxLights);
    shader.setFloatArray("uLightInnerCos", innerCos.data(), kMaxLights);
    shader.setFloatArray("uLightOuterCos", outerCos.data(), kMaxLights);
    shader.setVec3("uCameraPos", cameraPosition);
    shader.setVec3("uAmbient", glm::vec3(0.070f, 0.078f, 0.100f));
    shader.setInt("uAlbedo", 0);
    shader.setInt("uDebugMode", debugMode);
}

}
