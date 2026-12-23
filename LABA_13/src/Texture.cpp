#include "Texture.h"

#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

Texture2D loadTexture2D(const std::string& path)
{
    Texture2D result;

    stbi_set_flip_vertically_on_load(1);

    int width = 0, height = 0, channels = 0;
    unsigned char* data = stbi_load(path.c_str(), &width, &height, &channels, 4);
    if (!data)
    {
        std::cerr << "failed to load texture '" << path << "': " << stbi_failure_reason() << '\n';
        return result;
    }

    GLuint textureId = 0;
    glGenTextures(1, &textureId);
    glBindTexture(GL_TEXTURE_2D, textureId);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(data);

    result.id = textureId;
    result.width = width;
    result.height = height;
    result.channels = 4;
    std::cout << "loaded texture: " << path << " (" << width << "x" << height
              << ", source channels=" << channels << ", GL_RGBA8 + mipmaps)\n";
    return result;
}

void destroyTexture(Texture2D& texture)
{
    if (texture.id != 0)
        glDeleteTextures(1, &texture.id);
    texture.id = 0;
    texture.width = 0;
    texture.height = 0;
    texture.channels = 0;
}
