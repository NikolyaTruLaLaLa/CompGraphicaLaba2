#pragma once

#include <filesystem>
#include <vector>

namespace gfx {

// CPU-side image used for textures and for the font atlas.
struct Image {
    int width = 0;
    int height = 0;
    int channels = 0;
    std::vector<unsigned char> pixels;
};

// Loads PNG/JPG (anything stb_image understands). Throws on failure.
// flipVertically makes the first row of the file the bottom row in memory,
// which is what OBJ UVs expect. desiredChannels 0 keeps the file layout.
Image loadImage(const std::filesystem::path& path, bool flipVertically = false,
                int desiredChannels = 0);

} // namespace gfx
