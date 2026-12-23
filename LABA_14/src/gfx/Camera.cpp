#include "gfx/Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace gfx {
namespace {

constexpr float kMinPitch = -10.0f;
constexpr float kMaxPitch = 85.0f;

} // namespace

void Camera::setViewport(int width, int height) {
    width_ = std::max(width, 1);
    height_ = std::max(height, 1);
}

void Camera::setOrbit(float yawDegrees, float pitchDegrees, float distance) {
    yawDeg_ = yawDegrees;
    pitchDeg_ = std::clamp(pitchDegrees, kMinPitch, kMaxPitch);
    distance_ = std::clamp(distance, 0.8f, 25.0f);
}

void Camera::orbit(float deltaYawDegrees, float deltaPitchDegrees) {
    yawDeg_ += deltaYawDegrees;
    pitchDeg_ = std::clamp(pitchDeg_ + deltaPitchDegrees, kMinPitch, kMaxPitch);
}

void Camera::zoom(float factor) {
    distance_ = std::clamp(distance_ * factor, 0.8f, 25.0f);
}

glm::vec3 Camera::position() const {
    const float yaw = glm::radians(yawDeg_);
    const float pitch = glm::radians(pitchDeg_);
    const glm::vec3 offset(std::cos(pitch) * std::sin(yaw),
                           std::sin(pitch),
                           std::cos(pitch) * std::cos(yaw));
    return target_ + offset * distance_;
}

glm::mat4 Camera::view() const {
    return glm::lookAt(position(), target_, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 Camera::projection() const {
    const float aspect = static_cast<float>(width_) / static_cast<float>(height_);
    return glm::perspective(glm::radians(fovYDeg_), aspect, nearZ_, farZ_);
}

glm::mat4 Camera::viewProjection() const {
    return projection() * view();
}

} // namespace gfx
