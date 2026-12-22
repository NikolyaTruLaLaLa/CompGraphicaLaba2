#pragma once

// Загрузка и компиляция GLSL-программ из файлов.

#include <GL/glew.h>

struct ShaderProgram
{
    GLuint id = 0;
};

// Создаёт программу из вершинного и фрагментного шейдеров.
// При ошибке компиляции/линковки печатает лог драйвера и возвращает id == 0.
ShaderProgram createProgramFromFiles(const char* vertexPath, const char* fragmentPath);

// Удаляет программу и обнуляет id.
void destroyProgram(ShaderProgram& program);

// Количество живых шейдерных программ (для проверки освобождения ресурсов).
int liveProgramCount();

// Адрес uniform-переменной с проверкой на -1.
GLint getUniformLocation(const ShaderProgram& program, const char* name);
