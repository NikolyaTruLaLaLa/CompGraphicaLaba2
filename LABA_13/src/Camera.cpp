#include "Camera.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr float kPitchLimit = 1.55334303f; // ~89 градусов
const Vec3 kDefaultPosition{ 0.0f, 9.0f, 18.0f };
const Vec3 kWorldUp{ 0.0f, 1.0f, 0.0f };
}

Camera::Camera()
{
    reset();
}

void Camera::reset()
{
    position = kDefaultPosition;
    yaw = radians(-90.0f);
    // Смотрим из начальной позиции точно в начало координат.
    pitch = std::atan2(-position.y, std::sqrt(position.x * position.x + position.z * position.z));
    updateBasis();
}

void Camera::updateBasis()
{
    const float cosPitch = std::cos(pitch);
    front = normalize({
        cosPitch * std::cos(yaw),
        std::sin(pitch),
        cosPitch * std::sin(yaw)
    });

    right = normalize(cross(front, kWorldUp));
    if (length(right) < 1e-5f)
        right = { 1.0f, 0.0f, 0.0f };
    up = normalize(cross(right, front));
}

void Camera::addYaw(float deltaRadians)
{
    yaw += deltaRadians;
    // Держим yaw в пределах (-pi, pi], чтобы число не росло бесконечно.
    while (yaw > kPi)
        yaw -= 2.0f * kPi;
    while (yaw <= -kPi)
        yaw += 2.0f * kPi;
    updateBasis();
}

void Camera::addPitch(float deltaRadians)
{
    pitch = std::clamp(pitch + deltaRadians, -kPitchLimit, kPitchLimit);
    updateBasis();
}

void Camera::addMouseLook(float deltaX, float deltaY, float sensitivity)
{
    addYaw(deltaX * sensitivity);
    addPitch(-deltaY * sensitivity);
}

void Camera::move(float forwardAxis, float rightAxis, float upAxis, float deltaSeconds)
{
    Vec3 delta{};
    delta += front * (forwardAxis * moveSpeed * deltaSeconds);
    delta += right * (rightAxis * moveSpeed * deltaSeconds);
    delta += kWorldUp * (upAxis * moveSpeed * deltaSeconds);
    position += delta;
}

Mat4 Camera::viewMatrix() const
{
    return viewFromBasis(right, up, front, position);
}
