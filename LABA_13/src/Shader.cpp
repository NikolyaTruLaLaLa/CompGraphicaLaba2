#include "Shader.h"

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
int g_livePrograms = 0;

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

    if (text.size() >= 3 && static_cast<unsigned char>(text[0]) == 0xEF && static_cast<unsigned char>(text[1]) == 0xBB && static_cast<unsigned char>(text[2]) == 0xBF)
        text.erase(0, 3);

    return text;
}

void printShaderLog(GLuint shader, const char* path)
{
    GLint logLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength <= 1)
        return;

    std::vector<GLchar> log(static_cast<std::size_t>(logLength));
    GLsizei written = 0;
    glGetShaderInfoLog(shader, logLength, &written, log.data());
    std::cerr << "shader log (" << path << "):\n" << log.data() << '\n';
}

void printProgramLog(GLuint program)
{
    GLint logLength = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength <= 1)
        return;

    std::vector<GLchar> log(static_cast<std::size_t>(logLength));
    GLsizei written = 0;
    glGetProgramInfoLog(program, logLength, &written, log.data());
    std::cerr << "program log:\n" << log.data() << '\n';
}

GLuint compileShader(GLenum type, const std::string& source, const char* path)
{
    const GLuint shader = glCreateShader(type);
    if (shader == 0)
    {
        std::cerr << "could not create shader object (" << path << ")\n";
        return 0;
    }

    const GLchar* sources[] = { source.c_str() };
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
}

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

    std::cout << "linked shader program: " << vertexPath << " + " << fragmentPath
              << " (id = " << program << ")\n";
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

GLint getUniformLocation(const ShaderProgram& program, const char* name)
{
    return glGetUniformLocation(program.id, name);
}
