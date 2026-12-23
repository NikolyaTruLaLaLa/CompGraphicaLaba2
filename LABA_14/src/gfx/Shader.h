#pragma once

#include "gfx/GLCommon.h"

#include <filesystem>
#include <string>
#include <unordered_map>

#include <glm/glm.hpp>

namespace gfx {

// Owns a linked GL program. Compilation errors are reported as exceptions
// with the driver's info log attached.
//
// Supports a tiny preprocessor: lines of the form
//     #include "relative/path.glsl"
// are replaced with the file contents (relative to the including file).
class Shader {
public:
    Shader() = default;
    Shader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath);
    ~Shader();

    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;
    GLuint program() const { return program_; }

    void setFloat(const char* name, float value);
    void setInt(const char* name, int value);
    void setVec2(const char* name, const glm::vec2& value);
    void setVec3(const char* name, const glm::vec3& value);
    void setVec4(const char* name, const glm::vec4& value);
    void setMat3(const char* name, const glm::mat3& value);
    void setMat4(const char* name, const glm::mat4& value);

    void setIntArray(const char* name, const int* values, int count);
    void setFloatArray(const char* name, const float* values, int count);
    void setVec3Array(const char* name, const glm::vec3* values, int count);

private:
    GLint uniformLocation(const char* name);
    static std::string loadSource(const std::filesystem::path& path, int depth);
    static GLuint compile(GLenum stage, const std::filesystem::path& path,
                          const std::string& source);

    GLuint program_ = 0;
    std::unordered_map<std::string, GLint> uniforms_;
};

} // namespace gfx
