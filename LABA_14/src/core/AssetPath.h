#pragma once

#include <filesystem>
#include <string_view>

namespace core {

// Resolves a path relative to the assets directory, e.g. assetPath("shaders/mesh.vert").
// Looks next to the executable first (build output), then in the current directory.
std::filesystem::path assetPath(std::string_view relative);

} // namespace core
