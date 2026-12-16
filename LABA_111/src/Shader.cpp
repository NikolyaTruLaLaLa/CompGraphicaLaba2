#include "Shader.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
// Сколько шейдерных программ создано и ещё не удалено.
int g_livePrograms = 0;

// Читает файл целиком в строку. Пустая строка означает ошибку чтения.
std::string readTextFile(const char* path)
{
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        std::cerr << "could not open file: " << path << '\n';
        return {};
    }

    std::ostringstream content;
    content << file.rdbuf();
    std::string text = content.str();

    // Некоторые редакторы (и PowerShell) сохраняют файлы с BOM EF BB BF.
    // Компилятор GLSL отказывается разбирать такие символы, поэтому BOM срезаем:
    // иначе шейдер падает с "illegal non-ASCII character".
    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF &&
        static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF)
        text.erase(0, 3);

    return text;
}

// Печатает лог компиляции шейдера, если драйвер что-то в него записал.
void printShaderLog(GLuint shader, const char* path)
{
    GLint logLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength <= 1)
        return;

    std::vector<GLchar> log(static_cast<std::size_t>(logLength));
    GLsizei written = 0;
    glGetShaderInfoLog(shader, logLength, &written, log.data());
    std::cout << "shader log (" << path << "):\n" << log.data() << '\n';
}

// Печатает лог линковки программы.
void printProgramLog(GLuint program)
{
    GLint logLength = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength <= 1)
        return;

    std::vector<GLchar> log(static_cast<std::size_t>(logLength));
    GLsizei written = 0;
    glGetProgramInfoLog(program, logLength, &written, log.data());
    std::cout << "program log:\n" << log.data() << '\n';
}

// Компилирует один шейдер. Возвращает 0 при ошибке.
GLuint compileShader(GLenum type, const std::string& source, const char* path)
{
    const GLuint shader = glCreateShader(type);
    if (shader == 0)
    {
        std::cerr << "could not create shader object (" << path << ")\n";
        return 0;
    }

    const GLchar* sources[] = {source.c_str()};
    glShaderSource(shader, 1, sources, nullptr);
    glCompileShader(shader);

    GLint status = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &status);

    printShaderLog(shader, path);

    if (status != GL_TRUE)
    {
        std::cerr << "shader compilation failed: " << path << '\n';
        glDeleteShader(shader);
        return 0;
    }

    return shader;
}
} // namespace

ShaderProgram createProgramFromFiles(const char* vertexPath, const char* fragmentPath)
{
    ShaderProgram result;

    const std::string vertexSource = readTextFile(vertexPath);
    const std::string fragmentSource = readTextFile(fragmentPath);
    if (vertexSource.empty() || fragmentSource.empty())
        return result;

    const GLuint vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource, vertexPath);
    const GLuint fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);

    if (vertexShader == 0 || fragmentShader == 0)
    {
        if (vertexShader != 0)
            glDeleteShader(vertexShader);
        if (fragmentShader != 0)
            glDeleteShader(fragmentShader);
        return result;
    }

    const GLuint program = glCreateProgram();
    if (program == 0)
    {
        std::cerr << "could not create program object\n";
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return result;
    }
    ++g_livePrograms;

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint linkStatus = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linkStatus);

    printProgramLog(program);

    // Шейдеры больше не нужны: программа хранит скомпилированный код внутри.
    glDetachShader(program, vertexShader);
    glDetachShader(program, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    if (linkStatus != GL_TRUE)
    {
        std::cerr << "program linking failed\n";
        glDeleteProgram(program);
        --g_livePrograms;
        return result;
    }

    result.id = program;
    return result;
}

void destroyProgram(ShaderProgram& program)
{
    glUseProgram(0);
    if (program.id != 0)
    {
        glDeleteProgram(program.id);
        --g_livePrograms;
    }
    program.id = 0;
}

int liveProgramCount()
{
    return g_livePrograms;
}
