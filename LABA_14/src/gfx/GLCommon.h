#pragma once

#include <GL/glew.h>

#include <string>

namespace gfx {

// Initializes the OpenGL function loader. Must be called once, after the
// window and its GL context have been created.
void initLoader();

// Human readable GL version / renderer / GLSL version block for logs.
std::string glInfoString();

} // namespace gfx
