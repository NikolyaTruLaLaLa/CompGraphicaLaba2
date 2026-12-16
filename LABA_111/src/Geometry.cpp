#include "Geometry.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>

namespace
{
constexpr float kPi = 3.14159265358979323846f;

// Счётчики живых GL-объектов: увеличиваются при создании, уменьшаются при
// удалении. Нужны для проверки на выходе, что ничего не забыли освободить.
int g_liveVertexArrays = 0;
int g_liveBuffers      = 0;

// Точка на плоскости — только позиция, цвет добавляется отдельно.
struct Point
{
    float x;
    float y;
};

float degreesToRadians(float degrees)
{
    return degrees * kPi / 180.0f;
}

// Точка на окружности: center + radius * (cos, sin). Угол отсчитывается от оси X
// против часовой стрелки, поэтому 90 градусов — это верхняя точка.
Point pointOnCircle(Vertex center, float radius, float angleDegrees)
{
    const float angle = degreesToRadians(angleDegrees);
    return {center.x + radius * std::cos(angle), center.y + radius * std::sin(angle)};
}

// Перевод HSV в RGB: так удобно задавать «радужный» набор цветов по номеру
// вершины (hue меняется по кругу).
struct Color
{
    float r;
    float g;
    float b;
};

Color hsvToRgb(float h, float s, float v)
{
    h = h - std::floor(h); // hue в диапазоне [0, 1)
    const float sector = h * 6.0f;
    const int index    = static_cast<int>(sector) % 6;
    const float f      = sector - std::floor(sector);

    const float p = v * (1.0f - s);
    const float q = v * (1.0f - s * f);
    const float t = v * (1.0f - s * (1.0f - f));

    switch (index)
    {
        case 0:  return {v, t, p};
        case 1:  return {q, v, p};
        case 2:  return {p, v, t};
        case 3:  return {p, q, v};
        case 4:  return {t, p, v};
        default: return {v, p, q};
    }
}

// Насыщенный цвет по оттенку
Color hueColor(float hue)
{
    return hsvToRgb(hue, 0.80f, 0.95f);
}

Vertex makeVertex(Point point, Color color)
{
    return {point.x, point.y, color.r, color.g, color.b};
}

// Точки дуги от startAngle до startAngle + sweep с шагом segments.
std::vector<Point> arcPoints(Vertex center, float radius, int segments, float startAngleDegrees,
                             float sweepDegrees)
{
    std::vector<Point> ring;
    ring.reserve(static_cast<std::size_t>(segments) + 1);
    for (int k = 0; k <= segments; ++k)
    {
        const float t = static_cast<float>(k) / static_cast<float>(segments);
        ring.push_back(pointOnCircle(center, radius, startAngleDegrees + sweepDegrees * t));
    }
    return ring;
}

// Настройка одного атрибута: size компонент типа GL_FLOAT с шагом stride и
// смещением offset внутри записи вершины.
void setupFloatAttribute(GLuint index, GLint size, GLsizei stride, std::size_t offset)
{
    glVertexAttribPointer(index, size, GL_FLOAT, GL_FALSE, stride,
                          reinterpret_cast<const void*>(offset));
    glEnableVertexAttribArray(index);
}
} // namespace

const char* primitiveName(GLenum primitive)
{
    switch (primitive)
    {
        case GL_TRIANGLES:      return "GL_TRIANGLES";
        case GL_TRIANGLE_FAN:   return "GL_TRIANGLE_FAN";
        case GL_TRIANGLE_STRIP: return "GL_TRIANGLE_STRIP";
        default:                return "unknown primitive";
    }
}

const char* vertexLayoutName(VertexLayout layout)
{
    return layout == VertexLayout::Interleaved ? "interleaved" : "separate";
}

int liveVertexArrayCount()
{
    return g_liveVertexArrays;
}

int liveBufferCount()
{
    return g_liveBuffers;
}

Shape::Shape(std::string name, GLenum primitive, std::vector<Vertex> vertices)
    : m_name(std::move(name)), m_primitive(primitive), m_vertices(std::move(vertices))
{
}

GLsizei Shape::triangleCount() const
{
    const GLsizei count = vertexCount();
    switch (m_primitive)
    {
        case GL_TRIANGLES:    return count / 3;
        case GL_TRIANGLE_FAN: return count >= 3 ? count - 2 : 0;
        default:              return 0;
    }
}

bool Shape::upload()
{
    if (m_vertices.empty())
        return false;

    // --- Вариант 1: interleaved ---------------------------------------------
    // Позиция и цвет лежат в одной записи, поэтому шаг одинаковый, а отличаются
    // только смещения: 0 для позиции и offsetof(r) для цвета.
    glGenVertexArrays(1, &m_vaoInterleaved);
    ++g_liveVertexArrays;
    glBindVertexArray(m_vaoInterleaved);

    glGenBuffers(1, &m_vboInterleaved);
    ++g_liveBuffers;
    glBindBuffer(GL_ARRAY_BUFFER, m_vboInterleaved);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(m_vertices.size() * sizeof(Vertex)),
                 m_vertices.data(), GL_STATIC_DRAW);

    setupFloatAttribute(0, 2, sizeof(Vertex), offsetof(Vertex, x)); // позиция
    setupFloatAttribute(1, 3, sizeof(Vertex), offsetof(Vertex, r)); // цвет

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    // --- Вариант 2: separate ------------------------------------------------
    // Два независимых потока: в первом только позиции, во втором только цвета.
    // Шаг в каждом потоке плотный (stride = 0), смещение тоже 0.
    std::vector<GLfloat> positions;
    std::vector<GLfloat> colors;
    positions.reserve(m_vertices.size() * 2);
    colors.reserve(m_vertices.size() * 3);
    for (const Vertex& vertex : m_vertices)
    {
        positions.push_back(vertex.x);
        positions.push_back(vertex.y);
        colors.push_back(vertex.r);
        colors.push_back(vertex.g);
        colors.push_back(vertex.b);
    }

    glGenVertexArrays(1, &m_vaoSeparate);
    ++g_liveVertexArrays;
    glBindVertexArray(m_vaoSeparate);

    glGenBuffers(1, &m_vboPositions);
    ++g_liveBuffers;
    glBindBuffer(GL_ARRAY_BUFFER, m_vboPositions);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(positions.size() * sizeof(GLfloat)),
                 positions.data(), GL_STATIC_DRAW);
    setupFloatAttribute(0, 2, 0, 0);

    glGenBuffers(1, &m_vboColors);
    ++g_liveBuffers;
    glBindBuffer(GL_ARRAY_BUFFER, m_vboColors);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(colors.size() * sizeof(GLfloat)),
                 colors.data(), GL_STATIC_DRAW);
    setupFloatAttribute(1, 3, 0, 0);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    return m_vaoInterleaved != 0 && m_vaoSeparate != 0;
}

void Shape::release()
{
    if (m_vboInterleaved != 0)
    {
        glDeleteBuffers(1, &m_vboInterleaved);
        --g_liveBuffers;
    }
    if (m_vaoInterleaved != 0)
    {
        glDeleteVertexArrays(1, &m_vaoInterleaved);
        --g_liveVertexArrays;
    }

    if (m_vboPositions != 0)
    {
        glDeleteBuffers(1, &m_vboPositions);
        --g_liveBuffers;
    }
    if (m_vboColors != 0)
    {
        glDeleteBuffers(1, &m_vboColors);
        --g_liveBuffers;
    }
    if (m_vaoSeparate != 0)
    {
        glDeleteVertexArrays(1, &m_vaoSeparate);
        --g_liveVertexArrays;
    }

    m_vboInterleaved = 0;
    m_vaoInterleaved = 0;
    m_vboPositions   = 0;
    m_vboColors      = 0;
    m_vaoSeparate    = 0;
}

void Shape::draw(GLsizei vertexCount, VertexLayout layout) const
{
    const GLuint vao = (layout == VertexLayout::Interleaved) ? m_vaoInterleaved : m_vaoSeparate;
    glBindVertexArray(vao);
    glDrawArrays(m_primitive, 0, vertexCount);
    glBindVertexArray(0);
}

std::vector<Vertex> quadrilateralVertices()
{
    // Трапеция, обход против часовой стрелки: A -> B -> C -> D.
    const Point a{-0.88f, 0.18f};
    const Point b{-0.38f, 0.18f};
    const Point c{-0.48f, 0.72f};
    const Point d{-0.78f, 0.72f};

    // Четыре угла — четыре оттенка. Вершины A и C повторяются во втором
    // треугольнике, но цвет у них одинаковый, поэтому шва на градиенте нет.
    const Vertex va = makeVertex(a, hueColor(0.02f));
    const Vertex vb = makeVertex(b, hueColor(0.28f));
    const Vertex vc = makeVertex(c, hueColor(0.58f));
    const Vertex vd = makeVertex(d, hueColor(0.80f));

    return {va, vb, vc, va, vc, vd};
}

std::vector<Vertex> regularPentagonVertices(Vertex center, GLfloat radius, GLfloat startAngleDegrees)
{
    // Пять вершин правильного пятиугольника: угол между соседними — 72 градуса.
    std::vector<Vertex> ring;
    ring.reserve(5);
    for (int k = 0; k < 5; ++k)
    {
        const Point point = pointOnCircle(center, radius, startAngleDegrees + 72.0f * static_cast<float>(k));
        ring.push_back(makeVertex(point, hueColor(0.2f * static_cast<float>(k))));
    }

    // Триангуляция веером из вершины P0: (P0 P1 P2), (P0 P2 P3), (P0 P3 P4).
    std::vector<Vertex> triangles;
    triangles.reserve(9);
    for (int k = 1; k + 1 < 5; ++k)
    {
        triangles.push_back(ring[0]);
        triangles.push_back(ring[k]);
        triangles.push_back(ring[k + 1]);
    }

    return triangles;
}

std::vector<Vertex> fanAsTriangleFan(Vertex center, GLfloat radius, int segments,
                                     GLfloat startAngleDegrees, GLfloat sweepDegrees)
{
    // GL_TRIANGLE_FAN: первая вершина общая, дальше идут точки дуги.
    // На segments треугольников нужно segments + 2 вершин.
    std::vector<Vertex> vertices;
    vertices.reserve(static_cast<std::size_t>(segments) + 2);

    // Центр веера — почти белый, чтобы градиент расходился от центра к дуге.
    vertices.push_back(makeVertex(Point{center.x, center.y}, hsvToRgb(0.0f, 0.05f, 0.95f)));

    const std::vector<Point> ring = arcPoints(center, radius, segments, startAngleDegrees, sweepDegrees);
    for (std::size_t k = 0; k < ring.size(); ++k)
    {
        const float hue = static_cast<float>(k) / static_cast<float>(segments);
        vertices.push_back(makeVertex(ring[k], hueColor(hue)));
    }

    return vertices;
}

std::vector<Vertex> fanAsTriangleList(Vertex center, GLfloat radius, int segments,
                                      GLfloat startAngleDegrees, GLfloat sweepDegrees)
{
    // Тот же веер, но каждый сектор — отдельный треугольник: 3 вершины на сектор.
    // Цвета те же, что и в режиме fan: центр белый, дуга по кругу оттенков.
    std::vector<Vertex> vertices;
    vertices.reserve(static_cast<std::size_t>(segments) * 3);

    const Vertex fanCenter = makeVertex(Point{center.x, center.y}, hsvToRgb(0.0f, 0.05f, 0.95f));
    const std::vector<Point> ring = arcPoints(center, radius, segments, startAngleDegrees, sweepDegrees);

    for (int k = 0; k < segments; ++k)
    {
        const float hueA = static_cast<float>(k) / static_cast<float>(segments);
        const float hueB = static_cast<float>(k + 1) / static_cast<float>(segments);

        vertices.push_back(fanCenter);
        vertices.push_back(makeVertex(ring[static_cast<std::size_t>(k)], hueColor(hueA)));
        vertices.push_back(makeVertex(ring[static_cast<std::size_t>(k) + 1], hueColor(hueB)));
    }

    return vertices;
}
