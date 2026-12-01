#include "Shader.h"
#include "GLUtils.h"
#include <iostream>
#include <vector>

// ---------------------------------------------------------------
// Исходный код шейдеров
// ---------------------------------------------------------------

// Исходный код вершинного шейдера
static const char* VertexShaderSource = R"(
    #version 330 core
    in vec2 coord;
    void main() {
        gl_Position = vec4(coord, 0.0, 1.0);
    }
)";

// Исходный код фрагментного шейдера
static const char* FragShaderSource = R"(
    #version 330 core
    out vec4 color;
    void main() {
        color = vec4(0, 1, 0, 1);
    }
)";

// ---------------------------------------------------------------
// Логи компиляции и линковки
// ---------------------------------------------------------------

// Лог компиляции шейдера
static void ShaderLog(GLuint shader)
{
    int infologLen = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1)
    {
        int charsWritten = 0;
        std::vector<char> infoLog(infologLen);
        glGetShaderInfoLog(shader, infologLen, &charsWritten, infoLog.data());
        std::cout << "InfoLog: " << infoLog.data() << std::endl;
    }
}

// Лог линковки шейдерной программы
static void ProgramLog(GLuint program)
{
    int infologLen = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &infologLen);
    if (infologLen > 1)
    {
        int charsWritten = 0;
        std::vector<char> infoLog(infologLen);
        glGetProgramInfoLog(program, infologLen, &charsWritten, infoLog.data());
        std::cout << "Program InfoLog: " << infoLog.data() << std::endl;
    }
}

// ---------------------------------------------------------------
// Создание и компиляция одного шейдера
// ---------------------------------------------------------------
static GLuint CompileShader(GLenum type, const char* source)
{
    // Создаём шейдер
    GLuint shader = glCreateShader(type);
    if (shader == 0)
    {
        std::cerr << "could not create shader" << std::endl;
        checkOpenGLerror("glCreateShader");
        return 0;
    }
    checkOpenGLerror("glCreateShader");

    // Передаём исходный код
    glShaderSource(shader, 1, &source, NULL);
    checkOpenGLerror("glShaderSource");

    // Компилируем шейдер
    glCompileShader(shader);
    checkOpenGLerror("glCompileShader");

    ShaderLog(shader);

    // Проверяем статус компиляции
    int compile_ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compile_ok);
    if (!compile_ok)
    {
        std::cerr << "error compile shader" << std::endl;
        glDeleteShader(shader);
        checkOpenGLerror("glDeleteShader");
        return 0;
    }

    return shader;
}

// ---------------------------------------------------------------
// Инициализация шейдеров и шейдерной программы
// ---------------------------------------------------------------
ShaderProgram InitShader()
{
    ShaderProgram result;

    // ---------------- Вершинный шейдер ----------------
    std::cout << "vertex shader \n";
    GLuint vShader = CompileShader(GL_VERTEX_SHADER, VertexShaderSource);

    // ---------------- Фрагментный шейдер ----------------
    std::cout << "fragment shader \n";
    GLuint fShader = CompileShader(GL_FRAGMENT_SHADER, FragShaderSource);

    if (vShader == 0 || fShader == 0)
    {
        if (vShader != 0) { glDeleteShader(vShader); checkOpenGLerror("glDeleteShader (vertex)"); }
        if (fShader != 0) { glDeleteShader(fShader); checkOpenGLerror("glDeleteShader (fragment)"); }
        return result;
    }

    // ---------------- Шейдерная программа ----------------
    GLuint program = glCreateProgram();
    if (program == 0)
    {
        std::cerr << "could not create program" << std::endl;
        checkOpenGLerror("glCreateProgram");
        glDeleteShader(vShader);
        glDeleteShader(fShader);
        checkOpenGLerror("glDeleteShader");
        return result;
    }
    checkOpenGLerror("glCreateProgram");

    // Присоединяем шейдеры к программе
    glAttachShader(program, vShader);
    checkOpenGLerror("glAttachShader (vertex)");

    glAttachShader(program, fShader);
    checkOpenGLerror("glAttachShader (fragment)");

    // Линкуем шейдерную программу
    glLinkProgram(program);
    checkOpenGLerror("glLinkProgram");

    // Проверяем статус сборки
    int link_ok = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &link_ok);
    if (!link_ok)
    {
        std::cout << "error attach shaders \n";
        ProgramLog(program);

        glDeleteProgram(program);
        checkOpenGLerror("glDeleteProgram");
        glDeleteShader(vShader);
        glDeleteShader(fShader);
        checkOpenGLerror("glDeleteShader");
        return result;
    }

    // Шейдерные объекты больше не нужны — они сохранены внутри программы
    glDetachShader(program, vShader);
    checkOpenGLerror("glDetachShader (vertex)");
    glDetachShader(program, fShader);
    checkOpenGLerror("glDetachShader (fragment)");

    glDeleteShader(vShader);
    checkOpenGLerror("glDeleteShader (vertex)");
    glDeleteShader(fShader);
    checkOpenGLerror("glDeleteShader (fragment)");

    // ---------- Связь между программой и шейдером ----------
    // Вытягиваем ID атрибута из собранной программы
    const char* attr_name = "coord"; // имя в шейдере
    GLint attrib = glGetAttribLocation(program, attr_name);
    checkOpenGLerror("glGetAttribLocation");

    if (attrib == -1)
    {
        std::cout << "could not bind attrib " << attr_name << std::endl;
        glDeleteProgram(program);
        checkOpenGLerror("glDeleteProgram");
        return result;
    }

    result.id = program;
    result.attribVertex = attrib;
    return result;
}

// ---------------------------------------------------------------
// Освобождение шейдерной программы
// ---------------------------------------------------------------
void ReleaseShader(ShaderProgram& program)
{
    // Передавая ноль, мы отключаем шейдерную программу
    glUseProgram(0);

    // Удаляем шейдерную программу
    if (program.id != 0)
        glDeleteProgram(program.id);
    checkOpenGLerror("glDeleteProgram");

    program.id = 0;
    program.attribVertex = -1;
}
