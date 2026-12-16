#pragma once
#include <GL/glew.h>

// Способ закрашивания фигуры
enum class ShadingMode
{
    Constant, // цвет задан константой во фрагментном шейдере
    Uniform,  // цвет передаётся из программы через uniform-переменную
    Gradient  // у каждой вершины свой цвет, цвета интерполируются между вершинами
};

// Результат сборки шейдерной программы
struct ShaderProgram
{
    GLuint id = 0;
    GLint attribCoord = -1;
    GLint attribColor = -1;   // есть только в градиентном шейдере
    GLint uniformColor = -1;  // есть только в режиме ShadingMode::Uniform
    GLint uniformOffset = -1; // сдвиг фигуры в координатах NDC
};

const char* ShadingModeName(ShadingMode mode);

// Собирает программу для выбранного способа закрашивания
ShaderProgram InitShader(ShadingMode mode);

// Задаёт цвет для режима ShadingMode::Uniform (для остальных режимов ничего не делает)
void SetUniformColor(const ShaderProgram& program, GLfloat r, GLfloat g, GLfloat b, GLfloat a = 1.0f);

// Сдвигает рисуемую фигуру (в координатах NDC)
void SetUniformOffset(const ShaderProgram& program, GLfloat x, GLfloat y);

void ReleaseShader(ShaderProgram& program);
