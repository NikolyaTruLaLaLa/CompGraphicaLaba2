#pragma once

#include <glm/glm.hpp>

namespace gfx {

// Orbit camera around a target point. Mouse drag changes yaw/pitch, wheel
// changes distance. The projection follows the framebuffer aspect ratio.
class Camera {
public:
    void setViewport(int width, int height);
    void setOrbit(float yawDegrees, float pitchDegrees, float distance);
    void orbit(float deltaYawDegrees, float deltaPitchDegrees);
    void zoom(float factor);

    void setTarget(const glm::vec3& target) { target_ = target; }
    glm::vec3 target() const { return target_; }
    glm::vec3 position() const;
    float distance() const { return distance_; }
    float yaw() const { return yawDeg_; }
    float pitch() const { return pitchDeg_; }

    glm::mat4 view() const;
    glm::mat4 projection() const;
    glm::mat4 viewProjection() const;

private:
    glm::vec3 target_{0.0f, 0.8f, 0.0f};
    float distance_ = 4.0f;
    float yawDeg_ = 32.0f;
    float pitchDeg_ = 18.0f;
    float fovYDeg_ = 45.0f;
    float nearZ_ = 0.05f;
    float farZ_ = 100.0f;
    int width_ = 1600;
    int height_ = 900;
};

} // namespace gfx
