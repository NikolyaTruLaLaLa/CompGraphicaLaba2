#include "Shape.h"
#include "GLUtils.h"

#include <cmath>
#include <cstddef>

namespace
{
constexpr float kPi = 3.14159265358979323846f;

struct Color
{
    float r;
    float g;
    float b;
};

// Перевод HSV в RGB: hue задаёт оттенок по кругу, s — насыщенность, v — яркость.
Color HsvToRgb(float h, float s, float v)
{
    h = h - std::floor(h);
    const float sector = h * 6.0f;
    const int index = static_cast<int>(sector) % 6;
    const float f = sector - std::floor(sector);

    const float p = v * (1.0f - s);
    const float q = v * (1.0f - s * f);
    const float t = v * (1.0f - s * (1.0f - f));

    switch (index)
    {
    case 0:  return { v, t, p };
    case 1:  return { q, v, p };
    case 2:  return { p, v, t };
    case 3:  return { p, q, v };
    case 4:  return { t, p, v };
    default: return { v, p, q };
    }
}

Vertex MakeVertex(float x, float y, float z, const Color& color, float u = 0.0f, float v = 0.0f)
{
    return Vertex{ x, y, z, color.r, color.g, color.b, u, v };
}

// Цвет угла куба — его координаты, переведённые в RGB, как у градиентного
// кубика из примера: один угол белый, противоположный чёрный, остальные —
// чистые красный, зелёный, синий, жёлтый, голубой и пурпурный.
Color CubeCornerColor(float x, float y, float z, bool colored)
{
    if (!colored)
        return { 1.0f, 1.0f, 1.0f };

    return {
        x > 0.0f ? 1.0f : 0.0f,
        y > 0.0f ? 1.0f : 0.0f,
        z > 0.0f ? 1.0f : 0.0f
    };
}
} // namespace

void InitMesh(Mesh& mesh, const std::vector<Vertex>& vertices)
{
    glGenVertexArrays(1, &mesh.vao);
    glGenBuffers(1, &mesh.vbo);

    glBindVertexArray(mesh.vao);
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)),
                 vertices.data(), GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, x)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, r)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex),
                          reinterpret_cast<const void*>(offsetof(Vertex, u)));

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    mesh.vertexCount = static_cast<GLsizei>(vertices.size());
    checkOpenGLerror("InitMesh");
}

void DrawMesh(const Mesh& mesh)
{
    glBindVertexArray(mesh.vao);
    glDrawArrays(GL_TRIANGLES, 0, mesh.vertexCount);
    glBindVertexArray(0);
}

void ReleaseMesh(Mesh& mesh)
{
    if (mesh.vbo != 0)
        glDeleteBuffers(1, &mesh.vbo);
    if (mesh.vao != 0)
        glDeleteVertexArrays(1, &mesh.vao);

    mesh.vao = 0;
    mesh.vbo = 0;
    mesh.vertexCount = 0;
}

std::vector<Vertex> BuildTetrahedron()
{
    // Правильный тетраэдр: вершина сверху, три вершины основания — снизу.
    // Центр масс находится в начале координат.
    const float radius = 0.72f;
    const float baseRadius = radius * 2.0f * std::sqrt(2.0f) / 3.0f;
    const float halfHeight = 2.0f * radius / 3.0f;

    // Цвета вершин — насыщенные тона по кругу HSV, как у градиентного кубика
    // из примера: красный сверху, зелёный, синий и жёлтый в основании.
    struct Corner
    {
        float x;
        float y;
        float z;
        float hue;
    };

    const Corner corners[4] = {
        { 0.0f, halfHeight, 0.0f, 0.0f },
        { baseRadius, -halfHeight, 0.0f, 1.0f / 3.0f },
        { -baseRadius * 0.5f, -halfHeight, baseRadius * std::sqrt(3.0f) * 0.5f, 2.0f / 3.0f },
        { -baseRadius * 0.5f, -halfHeight, -baseRadius * std::sqrt(3.0f) * 0.5f, 1.0f / 6.0f }
    };

    const int faces[4][3] = {
        { 0, 2, 1 },
        { 0, 3, 2 },
        { 0, 1, 3 },
        { 1, 2, 3 }
    };

    // Небольшое различие яркости граней, чтобы объём читался без освещения,
    // но цвета оставались такими же яркими, как у градиентного кубика.
    const float brightness[4] = { 1.0f, 0.94f, 0.88f, 0.82f };

    std::vector<Vertex> vertices;
    vertices.reserve(12);
    for (int face = 0; face < 4; ++face)
    {
        for (int i = 0; i < 3; ++i)
        {
            const Corner& corner = corners[faces[face][i]];
            Color color = HsvToRgb(corner.hue, 1.0f, 1.0f);
            color.r *= brightness[face];
            color.g *= brightness[face];
            color.b *= brightness[face];
            vertices.push_back(MakeVertex(corner.x, corner.y, corner.z, color));
        }
    }
    return vertices;
}

std::vector<Vertex> BuildCube(float halfSize, bool colored)
{
    const float h = halfSize;
    std::vector<Vertex> vertices;
    vertices.reserve(36);

    // Четыре угла грани: нижний левый, нижний правый, верхний правый, верхний левый.
    // Порядок обхода — против часовой стрелки, если смотреть снаружи.
    const auto addFace = [&](float x0, float y0, float z0,
                             float x1, float y1, float z1,
                             float x2, float y2, float z2,
                             float x3, float y3, float z3)
    {
        const Vertex a = MakeVertex(x0, y0, z0, CubeCornerColor(x0, y0, z0, colored), 0.0f, 0.0f);
        const Vertex b = MakeVertex(x1, y1, z1, CubeCornerColor(x1, y1, z1, colored), 1.0f, 0.0f);
        const Vertex c = MakeVertex(x2, y2, z2, CubeCornerColor(x2, y2, z2, colored), 1.0f, 1.0f);
        const Vertex d = MakeVertex(x3, y3, z3, CubeCornerColor(x3, y3, z3, colored), 0.0f, 1.0f);

        vertices.push_back(a);
        vertices.push_back(b);
        vertices.push_back(c);
        vertices.push_back(a);
        vertices.push_back(c);
        vertices.push_back(d);
    };

    addFace(h, -h, h,   h, -h, -h,   h, h, -h,   h, h, h);     // +X
    addFace(-h, -h, -h, -h, -h, h,   -h, h, h,   -h, h, -h);   // -X
    addFace(-h, h, h,   h, h, h,     h, h, -h,   -h, h, -h);   // +Y
    addFace(-h, -h, -h, h, -h, -h,   h, -h, h,   -h, -h, h);   // -Y
    addFace(-h, -h, h,  h, -h, h,    h, h, h,    -h, h, h);    // +Z
    addFace(h, -h, -h,  -h, -h, -h,  -h, h, -h,  h, h, -h);    // -Z

    return vertices;
}

std::vector<Vertex> BuildGradientCircle(float radius, int segments)
{
    std::vector<Vertex> vertices;
    vertices.reserve(static_cast<std::size_t>(segments) * 3);

    const Vertex center = MakeVertex(0.0f, 0.0f, 0.0f, Color{ 1.0f, 1.0f, 1.0f });
    for (int i = 0; i < segments; ++i)
    {
        const float t0 = static_cast<float>(i) / static_cast<float>(segments);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(segments);
        const float a0 = t0 * 2.0f * kPi;
        const float a1 = t1 * 2.0f * kPi;

        const Vertex p0 = MakeVertex(radius * std::cos(a0), radius * std::sin(a0), 0.0f,
                                     HsvToRgb(t0, 1.0f, 1.0f));
        const Vertex p1 = MakeVertex(radius * std::cos(a1), radius * std::sin(a1), 0.0f,
                                     HsvToRgb(t1, 1.0f, 1.0f));

        vertices.push_back(center);
        vertices.push_back(p0);
        vertices.push_back(p1);
    }
    return vertices;
}
