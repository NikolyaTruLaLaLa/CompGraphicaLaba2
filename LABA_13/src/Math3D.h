#pragma once

#include <cmath>

constexpr float kPi = 3.14159265358979323846f;

inline float radians(float degrees)
{
    return degrees * kPi / 180.0f;
}

struct Vec3
{
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    Vec3 operator+(const Vec3& other) const { return { x + other.x, y + other.y, z + other.z }; }
    Vec3 operator-(const Vec3& other) const { return { x - other.x, y - other.y, z - other.z }; }
    Vec3 operator*(float scalar) const { return { x * scalar, y * scalar, z * scalar }; }
    Vec3 operator/(float scalar) const { return { x / scalar, y / scalar, z / scalar }; }
    Vec3& operator+=(const Vec3& other) { x += other.x; y += other.y; z += other.z; return *this; }
};

inline float dot(const Vec3& a, const Vec3& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vec3 cross(const Vec3& a, const Vec3& b)
{
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

inline float length(const Vec3& v)
{
    return std::sqrt(dot(v, v));
}

inline Vec3 normalize(const Vec3& v)
{
    const float len = length(v);
    if (len < 1e-8f)
        return { 0.0f, 0.0f, 0.0f };
    return v / len;
}

struct Mat4
{
    // m[col * 4 + row] — column-major представление для glUniformMatrix4fv(..., GL_FALSE, ...)
    float m[16] = {
        1.0f, 0.0f, 0.0f, 0.0f,
        0.0f, 1.0f, 0.0f, 0.0f,
        0.0f, 0.0f, 1.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f
    };

    static Mat4 identity()
    {
        return Mat4{};
    }

    float* data() { return m; }
    const float* data() const { return m; }
};

inline Mat4 operator*(const Mat4& a, const Mat4& b)
{
    Mat4 result;
    for (int col = 0; col < 4; ++col)
    {
        for (int row = 0; row < 4; ++row)
        {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k)
                sum += a.m[k * 4 + row] * b.m[col * 4 + k];
            result.m[col * 4 + row] = sum;
        }
    }
    return result;
}

inline Mat4 translate(const Vec3& t)
{
    Mat4 r = Mat4::identity();
    r.m[12] = t.x;
    r.m[13] = t.y;
    r.m[14] = t.z;
    return r;
}

inline Mat4 scale(const Vec3& s)
{
    Mat4 r = Mat4::identity();
    r.m[0] = s.x;
    r.m[5] = s.y;
    r.m[10] = s.z;
    return r;
}

inline Mat4 scale(float s)
{
    return scale({ s, s, s });
}

inline Mat4 rotateY(float angle)
{
    const float c = std::cos(angle);
    const float s = std::sin(angle);
    Mat4 r = Mat4::identity();
    r.m[0] = c;
    r.m[2] = -s;
    r.m[8] = s;
    r.m[10] = c;
    return r;
}

inline Mat4 perspective(float fovYRadians, float aspect, float nearPlane, float farPlane)
{
    const float f = 1.0f / std::tan(fovYRadians * 0.5f);
    Mat4 r;
    for (float& value : r.m)
        value = 0.0f;
    r.m[0] = f / aspect;
    r.m[5] = f;
    r.m[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
    r.m[11] = -1.0f;
    r.m[14] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
    return r;
}

inline Mat4 viewFromBasis(const Vec3& right, const Vec3& up, const Vec3& front, const Vec3& eye)
{
    Mat4 r = Mat4::identity();
    r.m[0] = right.x;  r.m[4] = right.y;  r.m[8]  = right.z;  r.m[12] = -dot(right, eye);
    r.m[1] = up.x;     r.m[5] = up.y;     r.m[9]  = up.z;     r.m[13] = -dot(up, eye);
    r.m[2] = -front.x; r.m[6] = -front.y; r.m[10] = -front.z; r.m[14] = dot(front, eye);
    return r;
}
