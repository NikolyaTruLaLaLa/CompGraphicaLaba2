#include "Triangle.h"
#include "GLUtils.h"
#include <iostream>

// ---------------------------------------------------------------
// Вершины треугольника в нормализованных координатах (NDC)
// ---------------------------------------------------------------
static const Vertex TriangleVertices[] = {
    { -0.5f, -0.5f },
    {  0.5f, -0.5f },
    {  0.0f,  0.5f },
};

// ---------------------------------------------------------------
// Инициализация буфера вершин
// ---------------------------------------------------------------
void InitVBO(TriangleScene& scene)
{
    // Создаём VBO — буфер в видеопамяти
    glGenBuffers(1, &scene.vbo);
    checkOpenGLerror("glGenBuffers");

    if (scene.vbo == 0)
    {
        std::cerr << "could not create VBO" << std::endl;
        return;
    }

    // Делаем буфер текущим для массива вершин
    glBindBuffer(GL_ARRAY_BUFFER, scene.vbo);
    checkOpenGLerror("glBindBuffer");

    // Копируем данные треугольника в видеопамять
    glBufferData(GL_ARRAY_BUFFER, sizeof(TriangleVertices), TriangleVertices, GL_STATIC_DRAW);
    checkOpenGLerror("glBufferData");

    // Разбиндиваем буфер — больше он сейчас не нужен
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    checkOpenGLerror("glBindBuffer (unbind)");
}

// ---------------------------------------------------------------
// Отрисовка сцены
// ---------------------------------------------------------------
void Draw(const ShaderProgram& program, const TriangleScene& scene)
{
    if (program.id == 0 || scene.vbo == 0)
        return;

    // Делаем шейдерную программу текущей
    glUseProgram(program.id);
    checkOpenGLerror("glUseProgram");

    const GLuint attrib = static_cast<GLuint>(program.attribVertex);

    // Включаем использование атрибута вершины
    glEnableVertexAttribArray(attrib);
    checkOpenGLerror("glEnableVertexAttribArray");

    // Привязываем VBO и объясняем OpenGL, как читать из него координаты
    glBindBuffer(GL_ARRAY_BUFFER, scene.vbo);
    checkOpenGLerror("glBindBuffer");

    glVertexAttribPointer(attrib, 2, GL_FLOAT, GL_FALSE,
                          static_cast<GLsizei>(sizeof(Vertex)), reinterpret_cast<const void*>(0));
    checkOpenGLerror("glVertexAttribPointer");

    // Рисуем треугольник: 3 вершины, начиная с нулевой
    glDrawArrays(GL_TRIANGLES, 0, 3);
    checkOpenGLerror("glDrawArrays");

    // Возвращаем состояние OpenGL в исходный вид
    glDisableVertexAttribArray(attrib);
    checkOpenGLerror("glDisableVertexAttribArray");

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    checkOpenGLerror("glBindBuffer (unbind)");

    glUseProgram(0);
    checkOpenGLerror("glUseProgram (disable)");
}

// ---------------------------------------------------------------
// Освобождение буфера
// ---------------------------------------------------------------
void ReleaseVBO(TriangleScene& scene)
{
    if (scene.vbo != 0)
    {
        glDeleteBuffers(1, &scene.vbo);
        checkOpenGLerror("glDeleteBuffers");
    }

    scene.vbo = 0;
}
