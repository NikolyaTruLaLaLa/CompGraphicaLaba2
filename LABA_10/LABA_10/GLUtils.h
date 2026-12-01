#pragma once

// Общие вспомогательные функции для работы с OpenGL:
// проверка ошибок и расшифровка их кодов.

#include <GL/glew.h>

#include <iostream>

// Текстовое описание кода ошибки OpenGL
inline const char* GLerrorString(GLenum error)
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

// Проверка ошибок OpenGL: если они есть, выводим в консоль их тип.
// Вызывается после каждого действия, которое может завершиться неудачей.
inline void checkOpenGLerror(const char* action = "")
{
    // Ограничиваем число итераций: без активного контекста glGetError
    // может возвращать ошибку бесконечно
    for (int i = 0; i < 32; ++i)
    {
        GLenum err = glGetError();
        if (err == GL_NO_ERROR)
            return;

        std::cerr << "OpenGL error after " << action << ": "
                  << GLerrorString(err) << " (0x" << std::hex << err << std::dec << ")"
                  << std::endl;
    }
}
