#pragma once

// Перспективная камера (free-fly):
//  - движение вперёд/назад вдоль направления взгляда (W/S),
//  - влево/вправо (A/D), вверх/вниз по мировой оси Y (E/Q),
//  - поворот по горизонтали и вертикали (мышь с зажатой кнопкой или стрелки).

#include "Math3D.h"

class Camera
{
public:
    Camera();

    void addYaw(float deltaRadians);
    void addPitch(float deltaRadians);
    void addMouseLook(float deltaX, float deltaY, float sensitivity = 0.0026f);

    // forwardAxis > 0 — вперёд (туда, куда смотрит камера), rightAxis > 0 — вправо,
    // upAxis > 0 — вверх по мировой оси Y.
    void move(float forwardAxis, float rightAxis, float upAxis, float deltaSeconds);

    Mat4 viewMatrix() const;

    float fovY = radians(48.0f);
    float nearPlane = 0.08f;
    float farPlane = 300.0f;
    float moveSpeed = 7.5f;
    float keyRotateSpeed = 1.35f; // радиан/с для стрелок

private:
    void reset();
    void updateBasis();

    Vec3 position;
    Vec3 front{ 0.0f, 0.0f, -1.0f };
    Vec3 right{ 1.0f, 0.0f, 0.0f };
    Vec3 up{ 0.0f, 1.0f, 0.0f };
    float yaw = 0.0f;
    float pitch = 0.0f;
};
