#pragma once

#include <cmath>

// Минимальная математика для 3D-сцены: вектор и матрицы 4x4.
// Матрицы хранятся по столбцам — в том виде, в котором их ждёт OpenGL.

struct Vec3
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Mat4
{
    float m[16];
};

inline Mat4 IdentityMatrix()
{
    return Mat4{ {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    } };
}

// Произведение матриц: сначала применяется b, затем a.
inline Mat4 Multiply(const Mat4& a, const Mat4& b)
{
    Mat4 result{};
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            result.m[column * 4 + row] =
                a.m[0 * 4 + row] * b.m[column * 4 + 0] +
                a.m[1 * 4 + row] * b.m[column * 4 + 1] +
                a.m[2 * 4 + row] * b.m[column * 4 + 2] +
                a.m[3 * 4 + row] * b.m[column * 4 + 3];
        }
    }
    return result;
}

inline Mat4 TranslationMatrix(float x, float y, float z)
{
    Mat4 result = IdentityMatrix();
    result.m[12] = x;
    result.m[13] = y;
    result.m[14] = z;
    return result;
}

inline Mat4 ScaleMatrix(float x, float y, float z)
{
    Mat4 result = IdentityMatrix();
    result.m[0] = x;
    result.m[5] = y;
    result.m[10] = z;
    return result;
}

inline Mat4 RotationXMatrix(float degrees)
{
    constexpr float kPi = 3.14159265358979323846f;
    const float radians = degrees * kPi / 180.0f;
    const float c = std::cos(radians);
    const float s = std::sin(radians);

    Mat4 result = IdentityMatrix();
    result.m[5] = c;
    result.m[6] = s;
    result.m[9] = -s;
    result.m[10] = c;
    return result;
}

inline Mat4 RotationYMatrix(float degrees)
{
    constexpr float kPi = 3.14159265358979323846f;
    const float radians = degrees * kPi / 180.0f;
    const float c = std::cos(radians);
    const float s = std::sin(radians);

    Mat4 result = IdentityMatrix();
    result.m[0] = c;
    result.m[2] = -s;
    result.m[8] = s;
    result.m[10] = c;
    return result;
}

inline Mat4 PerspectiveMatrix(float fovYDegrees, float aspect, float nearZ, float farZ)
{
    constexpr float kPi = 3.14159265358979323846f;
    const float f = 1.0f / std::tan(fovYDegrees * kPi / 360.0f);

    Mat4 result{};
    result.m[0] = f / aspect;
    result.m[5] = f;
    result.m[10] = (farZ + nearZ) / (nearZ - farZ);
    result.m[11] = -1.0f;
    result.m[14] = (2.0f * farZ * nearZ) / (nearZ - farZ);
    return result;
}
