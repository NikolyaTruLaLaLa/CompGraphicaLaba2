#include "gfx/Image.h"

#include <stdexcept>
#include <string>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace gfx {

Image loadImage(const std::filesystem::path& path, bool flipVertically, int desiredChannels) {
    stbi_set_flip_vertically_on_load(flipVertically ? 1 : 0);

    int width = 0;
    int height = 0;
    int channels = 0;

    stbi_uc* data = stbi_load(path.string().c_str(), &width, &height, &channels, desiredChannels);
    if (data == nullptr) {
        const char* reason = stbi_failure_reason();
        stbi_set_flip_vertically_on_load(0);
        throw std::runtime_error("Failed to load image '" + path.string() + "': " +
                                 (reason != nullptr ? reason : "unknown error"));
    }

    Image image;
    image.width = width;
    image.height = height;
    image.channels = desiredChannels > 0 ? desiredChannels : channels;
    image.pixels.assign(data, data + static_cast<std::size_t>(width) * static_cast<std::size_t>(height) *
                                    static_cast<std::size_t>(image.channels));

    stbi_image_free(data);
    stbi_set_flip_vertically_on_load(0);
    return image;
}

} // namespace gfx
