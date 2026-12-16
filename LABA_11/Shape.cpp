#include "Shape.h"
#include "GLUtils.h"
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
constexpr GLfloat Pi = 3.14159265358979323846f;

struct Color
{
    GLfloat r;
    GLfloat g;
    GLfloat b;
};

// Перевод цвета из модели HSV в RGB - удобно для радужного градиента
Color HsvToRgb(GLfloat h, GLfloat s, GLfloat v)
{
    h = std::fmod(h, 1.0f);
    if (h < 0.0f)
        h += 1.0f;

    const GLfloat h6 = h * 6.0f;
    const int sector = static_cast<int>(std::floor(h6));
    const GLfloat f = h6 - static_cast<GLfloat>(sector);

    const GLfloat p = v * (1.0f - s);
    const GLfloat q = v * (1.0f - s * f);
    const GLfloat t = v * (1.0f - s * (1.0f - f));

    switch (sector % 6)
    {
    case 0:  return { v, t, p };
    case 1:  return { q, v, p };
    case 2:  return { p, v, t };
    case 3:  return { p, q, v };
    case 4:  return { t, p, v };
    default: return { v, p, q };
    }
}

void PushVertex(std::vector<Vertex>& vertices, GLfloat x, GLfloat y, const Color& color)
{
    vertices.push_back(Vertex{ x, y, color.r, color.g, color.b });
}

void PushTriangle(std::vector<Vertex>& vertices,
                  GLfloat x0, GLfloat y0, const Color& c0,
                  GLfloat x1, GLfloat y1, const Color& c1,
                  GLfloat x2, GLfloat y2, const Color& c2)
{
    PushVertex(vertices, x0, y0, c0);
    PushVertex(vertices, x1, y1, c1);
    PushVertex(vertices, x2, y2, c2);
}

// Четырёхугольник (трапеция) из двух треугольников: 6 вершин
std::vector<Vertex> BuildQuad(GLfloat width, GLfloat height)
{
    const GLfloat hw = width * 0.5f;
    const GLfloat hh = height * 0.5f;

    // Четыре вершины выпуклого четырёхугольника
    const GLfloat xs[4] = { -hw, hw, hw * 0.6f, -hw * 0.85f };
    const GLfloat ys[4] = { -hh, -hh, hh, hh };

    // Каждая вершина - своего цвета (для градиентной закраски)
    const Color colors[4] = {
        { 1.0f, 0.0f, 0.0f }, // красный
        { 0.0f, 1.0f, 0.0f }, // зелёный
        { 0.0f, 0.0f, 1.0f }, // синий
        { 1.0f, 1.0f, 0.0f }, // жёлтый
    };

    std::vector<Vertex> vertices;
    PushTriangle(vertices, xs[0], ys[0], colors[0], xs[1], ys[1], colors[1], xs[2], ys[2], colors[2]);
    PushTriangle(vertices, xs[0], ys[0], colors[0], xs[2], ys[2], colors[2], xs[3], ys[3], colors[3]);
    return vertices;
}

// Веер: треугольники, выходящие из одной точки (центра) к дуге.
// segments треугольников - segments * 3 вершин
std::vector<Vertex> BuildFan(GLfloat radius, int segments)
{
    const GLfloat centerX = 0.0f;
    const GLfloat centerY = -radius * 0.5f;
    const Color centerColor{ 1.0f, 1.0f, 1.0f };

    std::vector<Vertex> vertices;
    for (int i = 0; i < segments; ++i)
    {
        const GLfloat t0 = static_cast<GLfloat>(i) / static_cast<GLfloat>(segments);
        const GLfloat t1 = static_cast<GLfloat>(i + 1) / static_cast<GLfloat>(segments);

        const GLfloat a0 = t0 * Pi;
        const GLfloat a1 = t1 * Pi;

        const GLfloat x0 = centerX + radius * std::cos(a0);
        const GLfloat y0 = centerY + radius * std::sin(a0);
        const GLfloat x1 = centerX + radius * std::cos(a1);
        const GLfloat y1 = centerY + radius * std::sin(a1);

        // Цвет плавно меняется вдоль дуги
        const Color c0 = HsvToRgb(t0 * 0.8f, 0.9f, 1.0f);
        const Color c1 = HsvToRgb(t1 * 0.8f, 0.9f, 1.0f);

        PushTriangle(vertices, centerX, centerY, centerColor, x0, y0, c0, x1, y1, c1);
    }
    return vertices;
}

// Правильный пятиугольник: разбиваем на 3 треугольника - 9 вершин
std::vector<Vertex> BuildPentagon(GLfloat radius)
{
    constexpr int sides = 5;

    GLfloat xs[sides];
    GLfloat ys[sides];
    Color colors[sides];

    for (int i = 0; i < sides; ++i)
    {
        // 90 градусов - вершина пятиугольника смотрит вверх
        const GLfloat angle = Pi * 0.5f + static_cast<GLfloat>(i) * 2.0f * Pi / static_cast<GLfloat>(sides);
        xs[i] = radius * std::cos(angle);
        ys[i] = radius * std::sin(angle);
        colors[i] = HsvToRgb(static_cast<GLfloat>(i) / static_cast<GLfloat>(sides), 0.85f, 1.0f);
    }

    std::vector<Vertex> vertices;
    for (int i = 1; i + 1 < sides; ++i)
        PushTriangle(vertices,
                     xs[0], ys[0], colors[0],
                     xs[i], ys[i], colors[i],
                     xs[i + 1], ys[i + 1], colors[i + 1]);
    return vertices;
}
} // namespace

void InitShapes(ShapeScene& scene)
{
    std::vector<Vertex> vertices;

    // Добавляет вершины фигуры в общий массив и запоминает её диапазон
    const auto append = [&vertices](const std::vector<Vertex>& part) -> DrawRange
    {
        DrawRange range;
        range.first = static_cast<GLint>(vertices.size());
        range.count = static_cast<GLsizei>(part.size());
        vertices.insert(vertices.end(), part.begin(), part.end());
        return range;
    };

    scene.quad = append(BuildQuad(0.50f, 0.40f));
    scene.fan = append(BuildFan(0.27f, 8));
    scene.pentagon = append(BuildPentagon(0.27f));

    glGenBuffers(1, &scene.vbo);
    checkOpenGLerror("glGenBuffers");

    if (scene.vbo == 0)
    {
        std::cerr << "could not create VBO" << std::endl;
        return;
    }

    glBindBuffer(GL_ARRAY_BUFFER, scene.vbo);
    checkOpenGLerror("glBindBuffer");

    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(vertices.size() * sizeof(Vertex)), vertices.data(), GL_STATIC_DRAW);
    checkOpenGLerror("glBufferData");

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    checkOpenGLerror("glBindBuffer (unbind)");

    // Значения, которые попадут в glDrawArrays(GL_TRIANGLES, first, count)
    std::cout << "quad:     glDrawArrays(GL_TRIANGLES, " << scene.quad.first << ", " << scene.quad.count << ")" << std::endl;
    std::cout << "fan:      glDrawArrays(GL_TRIANGLES, " << scene.fan.first << ", " << scene.fan.count << ")" << std::endl;
    std::cout << "pentagon: glDrawArrays(GL_TRIANGLES, " << scene.pentagon.first << ", " << scene.pentagon.count << ")" << std::endl;
}

void DrawShape(const ShaderProgram& program, const ShapeScene& scene, ShapeKind kind)
{
    if (program.id == 0 || scene.vbo == 0)
        return;

    const DrawRange* range = nullptr;
    switch (kind)
    {
    case ShapeKind::Quad:     range = &scene.quad;     break;
    case ShapeKind::Fan:      range = &scene.fan;      break;
    case ShapeKind::Pentagon: range = &scene.pentagon; break;
    }

    if (range == nullptr || range->count == 0)
        return;

    glUseProgram(program.id);
    checkOpenGLerror("glUseProgram");

    glBindBuffer(GL_ARRAY_BUFFER, scene.vbo);
    checkOpenGLerror("glBindBuffer");

    const GLuint attribCoord = static_cast<GLuint>(program.attribCoord);
    glEnableVertexAttribArray(attribCoord);
    checkOpenGLerror("glEnableVertexAttribArray (coord)");

    glVertexAttribPointer(attribCoord, 2, GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(sizeof(Vertex)), reinterpret_cast<const void*>(0));
    checkOpenGLerror("glVertexAttribPointer (coord)");

    // Атрибут цвета используется только градиентным шейдером
    if (program.attribColor != -1)
    {
        const GLuint attribColor = static_cast<GLuint>(program.attribColor);
        glEnableVertexAttribArray(attribColor);
        checkOpenGLerror("glEnableVertexAttribArray (color)");

        glVertexAttribPointer(attribColor, 3, GL_FLOAT, GL_FALSE,
                              static_cast<GLsizei>(sizeof(Vertex)),
                              reinterpret_cast<const void*>(2 * sizeof(GLfloat)));
        checkOpenGLerror("glVertexAttribPointer (color)");
    }

    // Первый параметр - с какой вершины начинать,
    // третий - сколько вершин (точек) рисовать
    glDrawArrays(GL_TRIANGLES, range->first, range->count);
    checkOpenGLerror("glDrawArrays");

    if (program.attribColor != -1)
    {
        glDisableVertexAttribArray(static_cast<GLuint>(program.attribColor));
        checkOpenGLerror("glDisableVertexAttribArray (color)");
    }

    glDisableVertexAttribArray(attribCoord);
    checkOpenGLerror("glDisableVertexAttribArray (coord)");

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    checkOpenGLerror("glBindBuffer (unbind)");

    glUseProgram(0);
    checkOpenGLerror("glUseProgram (disable)");
}

void ReleaseShapes(ShapeScene& scene)
{
    if (scene.vbo != 0)
    {
        glDeleteBuffers(1, &scene.vbo);
        checkOpenGLerror("glDeleteBuffers");
    }

    scene.vbo = 0;
    scene.quad = DrawRange{};
    scene.fan = DrawRange{};
    scene.pentagon = DrawRange{};
}
