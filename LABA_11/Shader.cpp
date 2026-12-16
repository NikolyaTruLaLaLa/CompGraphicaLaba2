#include "Shader.h"
#include "GLUtils.h"
#include <iostream>
#include <vector>

// Сдвиг фигуры на экране задаётся uniform-переменной,
// чтобы одну и ту же геометрию можно было нарисовать в разных местах окна
static const char* VertexShaderSource = R"(
    #version 330 core
    in vec2 coord;
    uniform vec2 uOffset;
    void main() {
        gl_Position = vec4(coord + uOffset, 0.0, 1.0);
    }
)";

// Вариант вершинного шейдера для градиентной закраски:
// цвет каждой вершины передаётся во фрагментный шейдер
static const char* VertexShaderGradientSource = R"(
    #version 330 core
    in vec2 coord;
    in vec3 color;
    uniform vec2 uOffset;
    out vec3 vColor;
    void main() {
        vColor = color;
        gl_Position = vec4(coord + uOffset, 0.0, 1.0);
    }
)";

// Плоское закрашивание: цвет задан константой в шейдере
static const char* FragShaderConstantSource = R"(
    #version 330 core
    out vec4 fragColor;
    void main() {
        fragColor = vec4(1.0, 0.55, 0.1, 1.0);
    }
)";

// Плоское закрашивание: цвет приходит из основной программы через uniform
static const char* FragShaderUniformSource = R"(
    #version 330 core
    uniform vec4 uColor;
    out vec4 fragColor;
    void main() {
        fragColor = uColor;
    }
)";

// Градиентное закрашивание: цвет интерполируется между вершинами
static const char* FragShaderGradientSource = R"(
    #version 330 core
    in vec3 vColor;
    out vec4 fragColor;
    void main() {
        fragColor = vec4(vColor, 1.0);
    }
)";

const char* ShadingModeName(ShadingMode mode)
{
    switch (mode)
    {
    case ShadingMode::Constant: return "constant";
    case ShadingMode::Uniform:  return "uniform";
    case ShadingMode::Gradient: return "gradient";
    }
    return "unknown";
}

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

static GLuint CompileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    if (shader == 0)
    {
        std::cerr << "could not create shader" << std::endl;
        checkOpenGLerror("glCreateShader");
        return 0;
    }
    checkOpenGLerror("glCreateShader");

    glShaderSource(shader, 1, &source, NULL);
    checkOpenGLerror("glShaderSource");

    glCompileShader(shader);
    checkOpenGLerror("glCompileShader");

    ShaderLog(shader);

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

ShaderProgram InitShader(ShadingMode mode)
{
    ShaderProgram result;

    const char* vertexSource = VertexShaderSource;
    const char* fragmentSource = FragShaderConstantSource;

    switch (mode)
    {
    case ShadingMode::Constant:
        break;
    case ShadingMode::Uniform:
        fragmentSource = FragShaderUniformSource;
        break;
    case ShadingMode::Gradient:
        vertexSource = VertexShaderGradientSource;
        fragmentSource = FragShaderGradientSource;
        break;
    }

    std::cout << "vertex shader (" << ShadingModeName(mode) << ")\n";
    GLuint vShader = CompileShader(GL_VERTEX_SHADER, vertexSource);

    std::cout << "fragment shader (" << ShadingModeName(mode) << ")\n";
    GLuint fShader = CompileShader(GL_FRAGMENT_SHADER, fragmentSource);

    if (vShader == 0 || fShader == 0)
    {
        if (vShader != 0) { glDeleteShader(vShader); checkOpenGLerror("glDeleteShader (vertex)"); }
        if (fShader != 0) { glDeleteShader(fShader); checkOpenGLerror("glDeleteShader (fragment)"); }
        return result;
    }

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

    glAttachShader(program, vShader);
    checkOpenGLerror("glAttachShader (vertex)");

    glAttachShader(program, fShader);
    checkOpenGLerror("glAttachShader (fragment)");

    glLinkProgram(program);
    checkOpenGLerror("glLinkProgram");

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

    glDetachShader(program, vShader);
    checkOpenGLerror("glDetachShader (vertex)");
    glDetachShader(program, fShader);
    checkOpenGLerror("glDetachShader (fragment)");

    glDeleteShader(vShader);
    checkOpenGLerror("glDeleteShader (vertex)");
    glDeleteShader(fShader);
    checkOpenGLerror("glDeleteShader (fragment)");

    const char* attr_name = "coord"; // имя в шейдере
    const GLint attribCoord = glGetAttribLocation(program, attr_name);
    checkOpenGLerror("glGetAttribLocation");

    if (attribCoord == -1)
    {
        std::cout << "could not bind attrib " << attr_name << std::endl;
        glDeleteProgram(program);
        checkOpenGLerror("glDeleteProgram");
        return result;
    }

    // Атрибут цвета есть только в градиентном шейдере
    const GLint attribColor = glGetAttribLocation(program, "color");
    checkOpenGLerror("glGetAttribLocation (color)");

    const GLint uniformOffset = glGetUniformLocation(program, "uOffset");
    checkOpenGLerror("glGetUniformLocation (uOffset)");
    if (uniformOffset == -1)
    {
        std::cout << "could not bind uniform uOffset" << std::endl;
        glDeleteProgram(program);
        checkOpenGLerror("glDeleteProgram");
        return result;
    }

    // Цвет через uniform есть только в соответствующем режиме
    const GLint uniformColor = glGetUniformLocation(program, "uColor");
    checkOpenGLerror("glGetUniformLocation (uColor)");
    if (mode == ShadingMode::Uniform && uniformColor == -1)
    {
        std::cout << "could not bind uniform uColor" << std::endl;
        glDeleteProgram(program);
        checkOpenGLerror("glDeleteProgram");
        return result;
    }

    result.id = program;
    result.attribCoord = attribCoord;
    result.attribColor = attribColor;
    result.uniformColor = uniformColor;
    result.uniformOffset = uniformOffset;
    return result;
}

void SetUniformColor(const ShaderProgram& program, GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{
    if (program.id == 0 || program.uniformColor == -1)
        return;

    glUseProgram(program.id);
    checkOpenGLerror("glUseProgram (uniform color)");

    glUniform4f(program.uniformColor, r, g, b, a);
    checkOpenGLerror("glUniform4f");
}

void SetUniformOffset(const ShaderProgram& program, GLfloat x, GLfloat y)
{
    if (program.id == 0 || program.uniformOffset == -1)
        return;

    glUseProgram(program.id);
    checkOpenGLerror("glUseProgram (uniform offset)");

    glUniform2f(program.uniformOffset, x, y);
    checkOpenGLerror("glUniform2f");
}

void ReleaseShader(ShaderProgram& program)
{
    glUseProgram(0);

    if (program.id != 0)
        glDeleteProgram(program.id);
    checkOpenGLerror("glDeleteProgram");

    program.id = 0;
    program.attribCoord = -1;
    program.attribColor = -1;
    program.uniformColor = -1;
    program.uniformOffset = -1;
}
