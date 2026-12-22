#pragma once
#include <GL/glew.h>
#include "Matrix.h"

// Наборы шейдеров для разных объектов сцены.
enum class ShaderKind
{
    Color,         // цвет вершин: тетраэдр и градиентный круг
    Textured,      // текстура + цвет вершин с регулируемым влиянием
    MixedTextures  // смешивание двух текстур в заданной пропорции
};

struct ShaderProgram
{
    GLuint id = 0;
    GLint uModel = -1;
    GLint uView = -1;
    GLint uProjection = -1;
    GLint uColorInfluence = -1; // только для Textured
    GLint uMix = -1;            // только для MixedTextures
};

ShaderProgram InitShader(ShaderKind kind);
void ReleaseShader(ShaderProgram& program);

// Делает программу активной и передаёт ей матрицы преобразований.
void UseShader(const ShaderProgram& program, const Mat4& model, const Mat4& view, const Mat4& projection);
