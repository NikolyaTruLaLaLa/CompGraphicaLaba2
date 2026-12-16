#pragma once

// -----------------------------------------------------------------------------
// Вспомогательные функции: проверка ошибок OpenGL и вывод сведений о контексте.
// -----------------------------------------------------------------------------

#include <GL/glew.h>

#include <SFML/Window/ContextSettings.hpp>

#include <fstream>
#include <iostream>
#include <vector>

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

// Сохраняет содержимое буфера кадра в BMP 24 бита (без сжатия).
// Зачем: скриншот средствами ОС для окна с OpenGL может дать пустой кадр,
// а glReadPixels возвращает ровно то, что нарисовала программа. Такой файл
// удобно вставлять в отчёт.
// glReadPixels отдаёт строки снизу вверх, и BMP хранит строки в том же порядке,
// поэтому переворачивать изображение не нужно.
inline bool saveFramebufferToBmp(const char* path, int width, int height)
{
    if (width <= 0 || height <= 0)
        return false;

    const std::size_t rowBytes = static_cast<std::size_t>(width) * 3;
    std::vector<unsigned char> pixels(rowBytes * static_cast<std::size_t>(height));

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());

    // OpenGL отдаёт пиксели в порядке RGB, а BMP хранит байты как BGR —
    // меняем красный и синий местами (одна операция на кадр).
    for (std::size_t i = 0; i + 2 < pixels.size(); i += 3)
    {
        const unsigned char blue = pixels[i + 2];
        pixels[i + 2]            = pixels[i];
        pixels[i]                = blue;
    }

    const std::size_t paddedRowBytes = (rowBytes + 3) & ~std::size_t{3};
    const std::size_t imageSize      = paddedRowBytes * static_cast<std::size_t>(height);
    const unsigned int fileSize      = static_cast<unsigned int>(54 + imageSize);

    std::ofstream out(path, std::ios::binary);
    if (!out)
        return false;

    const auto writeU16 = [&out](unsigned int value) {
        const char bytes[2] = {static_cast<char>(value & 0xFF), static_cast<char>((value >> 8) & 0xFF)};
        out.write(bytes, 2);
    };
    const auto writeU32 = [&out](unsigned int value) {
        const char bytes[4] = {static_cast<char>(value & 0xFF), static_cast<char>((value >> 8) & 0xFF),
                               static_cast<char>((value >> 16) & 0xFF),
                               static_cast<char>((value >> 24) & 0xFF)};
        out.write(bytes, 4);
    };

    // Заголовок файла BMP
    out.write("BM", 2);
    writeU32(fileSize);
    writeU16(0);
    writeU16(0);
    writeU32(54);

    // Заголовок изображения BMP (BITMAPINFOHEADER)
    writeU32(40);
    writeU32(static_cast<unsigned int>(width));
    writeU32(static_cast<unsigned int>(height));
    writeU16(1);  // число плоскостей
    writeU16(24); // бит на пиксель
    writeU32(0);  // без сжатия
    writeU32(static_cast<unsigned int>(imageSize));
    writeU32(2835); // 72 DPI по горизонтали
    writeU32(2835); // 72 DPI по вертикали
    writeU32(0);
    writeU32(0);

    // Строка BMP выравнивается по границе 4 байт, поэтому в конец добавляются нули.
    const std::vector<char> padding(paddedRowBytes - rowBytes, 0);
    for (int y = 0; y < height; ++y)
    {
        out.write(reinterpret_cast<const char*>(pixels.data() + static_cast<std::size_t>(y) * rowBytes),
                  static_cast<std::streamsize>(rowBytes));
        if (!padding.empty())
            out.write(padding.data(), static_cast<std::streamsize>(padding.size()));
    }

    return out.good();
}
