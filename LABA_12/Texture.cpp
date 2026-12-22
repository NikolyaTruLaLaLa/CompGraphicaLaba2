#include "Texture.h"
#include "GLUtils.h"

#include <vector>

namespace
{
struct Rgb
{
    unsigned char r;
    unsigned char g;
    unsigned char b;
};

using Image = std::vector<Rgb>;

GLuint UploadTexture(int size, const Image& pixels)
{
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, size, size, 0, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);

    glBindTexture(GL_TEXTURE_2D, 0);
    checkOpenGLerror("UploadTexture");
    return texture;
}
} // namespace

GLuint CreateCheckerTexture(int size)
{
    const Rgb light{ 248, 246, 238 };
    const Rgb dark{ 72, 98, 142 };
    const int cells = 8;

    Image pixels(static_cast<std::size_t>(size) * size);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            const int cellX = x * cells / size;
            const int cellY = y * cells / size;
            pixels[static_cast<std::size_t>(y) * size + x] = ((cellX + cellY) % 2 == 0) ? light : dark;
        }
    }
    return UploadTexture(size, pixels);
}

GLuint CreateBrickTexture(int size)
{
    const Rgb mortar{ 224, 216, 202 };
    const Rgb brick{ 180, 72, 52 };
    const int rows = 4;
    const int columns = 2;
    const int mortarSize = size / 64;
    const int rowHeight = size / rows;
    const int brickWidth = size / columns;

    Image pixels(static_cast<std::size_t>(size) * size);
    for (int y = 0; y < size; ++y)
    {
        const int row = y / rowHeight;
        const int localY = y % rowHeight;

        for (int x = 0; x < size; ++x)
        {
            const int shiftedX = (x + (row % 2 != 0 ? brickWidth / 2 : 0)) % size;
            const int localX = shiftedX % brickWidth;

            const bool isMortar = localX < mortarSize || localX >= brickWidth - mortarSize ||
                                  localY < mortarSize || localY >= rowHeight - mortarSize;
            pixels[static_cast<std::size_t>(y) * size + x] = isMortar ? mortar : brick;
        }
    }
    return UploadTexture(size, pixels);
}

GLuint CreateStripesTexture(int size)
{
    const Rgb turquoise{ 45, 188, 198 };
    const Rgb indigo{ 52, 70, 156 };
    const int stripes = 8;
    const int band = size / stripes;

    Image pixels(static_cast<std::size_t>(size) * size);
    for (int y = 0; y < size; ++y)
    {
        for (int x = 0; x < size; ++x)
        {
            const bool first = ((x + y) / band) % 2 == 0;
            pixels[static_cast<std::size_t>(y) * size + x] = first ? turquoise : indigo;
        }
    }
    return UploadTexture(size, pixels);
}

void ReleaseTexture(GLuint& texture)
{
    if (texture != 0)
        glDeleteTextures(1, &texture);
    texture = 0;
}
