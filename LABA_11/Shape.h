#pragma once
#include <GL/glew.h>
#include "Shader.h"

// Структура для описания вершины:
// координаты + собственный цвет вершины (нужен для градиентной закраски)
struct Vertex
{
    GLfloat x;
    GLfloat y;
    GLfloat r;
    GLfloat g;
    GLfloat b;
};

// Диапазон вершин одной фигуры в общем VBO:
// именно эти значения передаются в glDrawArrays(GL_TRIANGLES, first, count)
struct DrawRange
{
    GLint first = 0;
    GLsizei count = 0;
};

// Виды фигур
enum class ShapeKind
{
    Quad,
    Fan,
    Pentagon
};

// Сцена: один VBO, в котором подряд лежат вершины всех фигур
struct ShapeScene
{
    GLuint vbo = 0;
    DrawRange quad;
    DrawRange fan;
    DrawRange pentagon;
};

void InitShapes(ShapeScene& scene);

void DrawShape(const ShaderProgram& program, const ShapeScene& scene, ShapeKind kind);

void ReleaseShapes(ShapeScene& scene);
