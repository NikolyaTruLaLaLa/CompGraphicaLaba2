#pragma once

// -----------------------------------------------------------------------------
// Вспомогательные функции: проверка ошибок OpenGL и вывод сведений о контексте.
// -----------------------------------------------------------------------------

#include <GL/glew.h>

#include <SFML/Window/ContextSettings.hpp>

#include <iostream>

// Текстовое имя кода ошибки OpenGL
inline const char* glErrorString(GLenum error)
{
    switch (error)
    {
        case GL_NO_ERROR:                      return "GL_NO_ERROR";
        case GL_INVALID_ENUM:                  return "GL_INVALID_ENUM";
        case GL_INVALID_VALUE:                 return "GL_INVALID_VALUE";
        case GL_INVALID_OPERATION:             return "GL_INVALID_OPERATION";
        case GL_INVALID_FRAMEBUFFER_OPERATION: return "GL_INVALID_FRAMEBUFFER_OPERATION";
        case GL_OUT_OF_MEMORY:                 return "GL_OUT_OF_MEMORY";
        case GL_STACK_UNDERFLOW:               return "GL_STACK_UNDERFLOW";
        case GL_STACK_OVERFLOW:                return "GL_STACK_OVERFLOW";
        default:                               return "unknown error";
    }
}

// Проверка ошибок: печатает все накопившиеся ошибки и место, где они возникли.
// Вызывать после каждого действия, которое может завершиться неудачей.
// Ограничение в 32 итерации защищает от бесконечного цикла, если контекст уже
// потерян (тогда glGetError возвращает ошибку постоянно).
inline void checkGLError(const char* action = "")
{
    for (int i = 0; i < 32; ++i)
    {
        const GLenum error = glGetError();
        if (error == GL_NO_ERROR)
            return;

        std::cerr << "OpenGL error after " << action << ": " << glErrorString(error) << " (0x"
                  << std::hex << error << std::dec << ")\n";
    }
}

// Что реально выдал драйвер: версия, профиль, рендерер и лимиты.
// Параметр settings — это window.getSettings(), то есть фактически запрошенный
// у драйвера контекст, а не то, что мы просили: драйвер мог дать другой.
inline void printGLInfo(const sf::ContextSettings& settings, sf::Vector2u size)
{
    const auto glString = [](GLenum name) -> const char* {
        const GLubyte* value = glGetString(name);
        return value ? reinterpret_cast<const char*>(value) : "<нет>";
    };

    std::cout << "--- OpenGL context ---\n";
    std::cout << "  Vendor:   " << glString(GL_VENDOR) << '\n';
    std::cout << "  Renderer: " << glString(GL_RENDERER) << '\n';
    std::cout << "  Version:  " << glString(GL_VERSION) << '\n';
    std::cout << "  GLSL:     " << glString(GL_SHADING_LANGUAGE_VERSION) << '\n';
    std::cout << "  Requested profile: " << settings.majorVersion << '.' << settings.minorVersion;
    if (settings.attributeFlags & sf::ContextSettings::Attribute::Core)
        std::cout << " Core";
    else
        std::cout << " Compatibility";
    std::cout << '\n';
    std::cout << "  Antialiasing level: " << settings.antiAliasingLevel << '\n';
    std::cout << "  Depth bits: " << settings.depthBits
              << ", stencil bits: " << settings.stencilBits << '\n';

    GLint maxAttribs = 0;
    glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &maxAttribs);
    std::cout << "  Max vertex attributes: " << maxAttribs << '\n';
    std::cout << "  Window size: " << size.x << 'x' << size.y << '\n';

    checkGLError("printGLInfo");
    std::cout << "----------------------\n";
}

