#pragma once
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
inline void checkOpenGLerror(const char* action = "")
{
    for (int i = 0; i < 32; ++i)
    {
        const GLenum error = glGetError();
        if (error == GL_NO_ERROR)
            return;

        std::cerr << "OpenGL error after " << action << ": " << GLerrorString(error)
                  << " (0x" << std::hex << error << std::dec << ")" << std::endl;
    }
}
