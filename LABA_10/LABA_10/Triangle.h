#pragma once

// Вершинный буфер (VBO) и отрисовка треугольника.

#include <GL/glew.h>

#include "Shader.h"

// Структура для описания вершины
struct Vertex
{
    GLfloat x;
    GLfloat y;
};

// Сцена с одним треугольником
struct TriangleScene
{
    // ID Vertex Buffer Object (0 — буфер не создан)
    GLuint vbo = 0;
};

// Инициализация вершинного буфера
void InitVBO(TriangleScene& scene);

// Отрисовка сцены
void Draw(const ShaderProgram& program, const TriangleScene& scene);

// Освобождение вершинного буфера
void ReleaseVBO(TriangleScene& scene);
