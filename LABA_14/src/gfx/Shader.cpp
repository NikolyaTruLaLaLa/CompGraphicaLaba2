#include "gfx/Shader.h"

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace gfx {
namespace {

constexpr int kMaxIncludeDepth = 16;

std::string readFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open shader file: " + path.string());
    }
    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

std::string trim(const std::string& text) {
    const auto begin = text.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return {};
    }
    const auto end = text.find_last_not_of(" \t\r\n");
    return text.substr(begin, end - begin + 1);
}

std::string infoLog(GLuint object, bool isProgram) {
    GLint length = 0;
    if (isProgram) {
        glGetProgramiv(object, GL_INFO_LOG_LENGTH, &length);
    } else {
        glGetShaderiv(object, GL_INFO_LOG_LENGTH, &length);
    }

    std::string log(static_cast<std::size_t>(std::max(length, 1)), '\0');
    if (isProgram) {
        glGetProgramInfoLog(object, static_cast<GLsizei>(log.size()), nullptr, log.data());
    } else {
        glGetShaderInfoLog(object, static_cast<GLsizei>(log.size()), nullptr, log.data());
    }
    return log;
}

} // namespace

std::string Shader::loadSource(const std::filesystem::path& path, int depth) {
    if (depth > kMaxIncludeDepth) {
        throw std::runtime_error("Shader include depth exceeded at " + path.string());
    }

    const std::string source = readFile(path);
    std::istringstream lines(source);
    std::ostringstream result;
    std::string line;

    while (std::getline(lines, line)) {
        const std::string stripped = trim(line);
        if (stripped.rfind("#include", 0) == 0) {
            const auto open = stripped.find('"');
            const auto close = stripped.find('"', open == std::string::npos ? open : open + 1);
            if (open != std::string::npos && close != std::string::npos && close > open + 1) {
                const std::string relative = stripped.substr(open + 1, close - open - 1);
                const std::filesystem::path included = path.parent_path() / relative;
                result << loadSource(included, depth + 1) << '\n';
                continue;
            }
        }
        result << line << '\n';
    }

    return result.str();
}

Shader::Shader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath) {
    const GLuint vertex = compile(GL_VERTEX_SHADER, vertexPath, loadSource(vertexPath, 0));
    const GLuint fragment = compile(GL_FRAGMENT_SHADER, fragmentPath, loadSource(fragmentPath, 0));

    program_ = glCreateProgram();
    glAttachShader(program_, vertex);
    glAttachShader(program_, fragment);
    glLinkProgram(program_);

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint linked = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        const std::string log = infoLog(program_, true);
        glDeleteProgram(program_);
        program_ = 0;
        throw std::runtime_error("Shader link error:\n" + log);
    }
}

Shader::~Shader() {
    if (program_ != 0) {
        glDeleteProgram(program_);
    }
}

Shader::Shader(Shader&& other) noexcept
    : program_(other.program_), uniforms_(std::move(other.uniforms_)) {
    other.program_ = 0;
}

Shader& Shader::operator=(Shader&& other) noexcept {
    if (this != &other) {
        if (program_ != 0) {
            glDeleteProgram(program_);
        }
        program_ = other.program_;
        uniforms_ = std::move(other.uniforms_);
        other.program_ = 0;
    }
    return *this;
}

void Shader::use() const {
    glUseProgram(program_);
}

GLuint Shader::compile(GLenum stage, const std::filesystem::path& path,
                       const std::string& source) {
    const GLuint shader = glCreateShader(stage);
    const char* sourcePtr = source.c_str();
    glShaderSource(shader, 1, &sourcePtr, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        const std::string log = infoLog(shader, false);
        glDeleteShader(shader);
        throw std::runtime_error("Shader compile error (" + path.string() + "):\n" + log);
    }
    return shader;
}

GLint Shader::uniformLocation(const char* name) {
    const auto it = uniforms_.find(name);
    if (it != uniforms_.end()) {
        return it->second;
    }
    const GLint location = glGetUniformLocation(program_, name);
    uniforms_.emplace(name, location);
    return location;
}

void Shader::setFloat(const char* name, float value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) {
        glUniform1f(location, value);
    }
}

void Shader::setInt(const char* name, int value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) {
        glUniform1i(location, value);
    }
}

void Shader::setVec2(const char* name, const glm::vec2& value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) {
        glUniform2fv(location, 1, &value.x);
    }
}

void Shader::setVec3(const char* name, const glm::vec3& value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) {
        glUniform3fv(location, 1, &value.x);
    }
}

void Shader::setVec4(const char* name, const glm::vec4& value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) {
        glUniform4fv(location, 1, &value.x);
    }
}

void Shader::setMat3(const char* name, const glm::mat3& value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) {
        glUniformMatrix3fv(location, 1, GL_FALSE, &value[0][0]);
    }
}

void Shader::setMat4(const char* name, const glm::mat4& value) {
    const GLint location = uniformLocation(name);
    if (location >= 0) {
        glUniformMatrix4fv(location, 1, GL_FALSE, &value[0][0]);
    }
}

void Shader::setIntArray(const char* name, const int* values, int count) {
    const GLint location = uniformLocation(name);
    if (location >= 0 && count > 0) {
        glUniform1iv(location, count, values);
    }
}

void Shader::setFloatArray(const char* name, const float* values, int count) {
    const GLint location = uniformLocation(name);
    if (location >= 0 && count > 0) {
        glUniform1fv(location, count, values);
    }
}

void Shader::setVec3Array(const char* name, const glm::vec3* values, int count) {
    const GLint location = uniformLocation(name);
    if (location >= 0 && count > 0) {
        glUniform3fv(location, count, glm::value_ptr(values[0]));
    }
}

} // namespace gfx
