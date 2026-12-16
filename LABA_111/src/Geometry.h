#pragma once

// -----------------------------------------------------------------------------
// Геометрия: фигуры, их вершинные буферы и отрисовка.
//
// На этапе 4 вершина хранит не только позицию, но и свой цвет. Цвет — это
// атрибут вершины (location = 1), поэтому растеризатор интерполирует его между
// вершинами треугольника: получается градиентное закрашивание.
//
// Данные можно разложить по видеопамяти двумя способами, оба поддерживаются:
//   Interleaved — позиция и цвет чередуются в одном VBO: [x y r g b][x y r g b]...
//   Separate    — два VBO: один поток позиций, второй поток цветов.
// -----------------------------------------------------------------------------

#include <GL/glew.h>

#include <string>
#include <vector>

// Вершина: позиция + цвет.
struct Vertex
{
    GLfloat x; // позиция, атрибут 0
    GLfloat y;
    GLfloat r; // цвет, атрибут 1
    GLfloat g;
    GLfloat b;
};

// Способ раскладки вершинных данных в буферы.
enum class VertexLayout
{
    Interleaved, // позиция и цвет в одном потоке
    Separate     // позиции и цвета в разных потоках
};

// Имя раскладки для логов и заголовка окна.
const char* vertexLayoutName(VertexLayout layout);

class Shape
{
public:
    Shape(std::string name, GLenum primitive, std::vector<Vertex> vertices);

    // GL-объекты нельзя копировать: у каждого Shape свои VAO/VBO.
    Shape(const Shape&) = delete;
    Shape& operator=(const Shape&) = delete;

    // Создаёт оба варианта раскладки (interleaved и separate). Вызывать при
    // активном контексте OpenGL.
    bool upload();

    // Освобождает GL-объекты.
    void release();

    // Рисует первые vertexCount вершин, беря VAO выбранной раскладки.
    void draw(GLsizei vertexCount, VertexLayout layout) const;

    const std::string& name() const { return m_name; }
    GLenum primitive() const { return m_primitive; }
    GLsizei vertexCount() const { return static_cast<GLsizei>(m_vertices.size()); }

    // Сколько треугольников получится, если нарисовать все вершины.
    GLsizei triangleCount() const;

private:
    std::string m_name;
    GLenum m_primitive;
    std::vector<Vertex> m_vertices;

    // Раскладка interleaved: один VBO, атрибуты с разными смещениями.
    GLuint m_vaoInterleaved = 0;
    GLuint m_vboInterleaved = 0;

    // Раскладка separate: один VAO, но два VBO с разными потоками.
    GLuint m_vaoSeparate = 0;
    GLuint m_vboPositions = 0;
    GLuint m_vboColors = 0;
};

// Имя режима примитива для логов: "GL_TRIANGLES", "GL_TRIANGLE_FAN", ...
const char* primitiveName(GLenum primitive);

// Сколько VAO и VBO создано и ещё не удалено. На выходе из программы счётчики
// должны быть нулевыми — это простая проверка, что ресурсы освобождены.
int liveVertexArrayCount();
int liveBufferCount();

// --- Генераторы вершин -------------------------------------------------------
// Углы задаются в градусах: так формулы читаются ближе к записи на бумаге.
// Цвет каждой вершины выводится из её места в фигуре, поэтому вершины, которые
// повторяются в разных треугольниках (общие углы), получают один и тот же цвет
// и шва на градиенте не видно.

// Четырёхугольник (трапеция): 4 вершины, 2 треугольника, 6 вершин в списке.
// Обход вершин против часовой стрелки.
std::vector<Vertex> quadrilateralVertices();

// Правильный пятиугольник, разбитый на треугольники из вершины P0.
// Вершины на окружности радиуса radius с шагом 72 градуса: 9 вершин, 3 треугольника.
std::vector<Vertex> regularPentagonVertices(Vertex center, GLfloat radius, GLfloat startAngleDegrees);

// Веер, собранный как GL_TRIANGLE_FAN: центральная вершина + (segments + 1)
// точка дуги, всего segments + 2 вершин.
std::vector<Vertex> fanAsTriangleFan(Vertex center, GLfloat radius, int segments,
                                     GLfloat startAngleDegrees, GLfloat sweepDegrees);

// Тот же веер, но явным списком треугольников для GL_TRIANGLES:
// 3 вершины на каждый сектор.
std::vector<Vertex> fanAsTriangleList(Vertex center, GLfloat radius, int segments,
                                      GLfloat startAngleDegrees, GLfloat sweepDegrees);
