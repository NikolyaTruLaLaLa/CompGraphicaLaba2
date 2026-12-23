#pragma once
#include <GL/glew.h>

// Процедурные текстуры: рисунок строится в памяти и загружается в OpenGL.
GLuint CreateCheckerTexture(int size);
GLuint CreateBrickTexture(int size);
GLuint CreateStripesTexture(int size);

void ReleaseTexture(GLuint& texture);
