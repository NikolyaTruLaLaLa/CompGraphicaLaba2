#pragma once

// Загрузка 2D-текстур из файлов через stb_image (как в лекции 18).

#include <GL/glew.h>

#include <string>

struct Texture2D
{
    GLuint id = 0;
    int width = 0;
    int height = 0;
    int channels = 0;
};

// Загружает изображение, переворачивает по вертикали (stbi_set_flip_vertically_on_load),
// создаёт мипмапы и настраивает фильтрацию/повторение. При ошибке возвращает id == 0.
Texture2D loadTexture2D(const std::string& path);

void destroyTexture(Texture2D& texture);
