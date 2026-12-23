#include "core/AssetPath.h"

#include <windows.h>

#include <array>
#include <system_error>

namespace core {
namespace {

std::filesystem::path executableDirectory() {
    std::array<wchar_t, 32768> buffer{};
    const DWORD length = GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0 || length == buffer.size()) {
        return std::filesystem::current_path();
    }
    return std::filesystem::path(std::wstring(buffer.data(), length)).parent_path();
}

bool pathExists(const std::filesystem::path& path) {
    std::error_code error;
    return std::filesystem::exists(path, error);
}

} // namespace

std::filesystem::path assetPath(std::string_view relative) {
    const std::filesystem::path exeAssets = executableDirectory() / "assets";

    std::filesystem::path candidate = exeAssets / relative;
    if (pathExists(candidate)) {
        return candidate;
    }

    candidate = std::filesystem::current_path() / "assets" / relative;
    if (pathExists(candidate)) {
        return candidate;
    }

    return exeAssets / relative;
}

} // namespace core
