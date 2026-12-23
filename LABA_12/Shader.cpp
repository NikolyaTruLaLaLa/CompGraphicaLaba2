#include "Shader.h"
#include "GLUtils.h"

#include <iostream>
#include <vector>

namespace
{
// Общий вершинный шейдер: координаты, цвет и текстурные координаты
// приходят из VBO через атрибуты вершин.
const char* kVertexShaderSource = R"(
    #version 330 core
    layout(location = 0) in vec3 aPosition;
    layout(location = 1) in vec3 aColor;
    layout(location = 2) in vec2 aTexCoord;

    uniform mat4 uModel;
    uniform mat4 uView;
    uniform mat4 uProjection;

    out vec3 vColor;
    out vec2 vTexCoord;

    void main()
    {
        vColor = aColor;
        vTexCoord = aTexCoord;
        gl_Position = uProjection * uView * uModel * vec4(aPosition, 1.0);
    }
)";

// Цвет берётся из цветов вершин и интерполируется по поверхности.
const char* kColorFragmentSource = R"(
    #version 330 core
    in vec3 vColor;
    out vec4 fragColor;

    void main()
    {
        fragColor = vec4(vColor, 1.0);
    }
)";

// Текстура смешивается с цветами вершин: uColorInfluence = 0 — чистая текстура,
// uColorInfluence = 1 — градиент цветов вершин, как у градиентного кубика.
const char* kTexturedFragmentSource = R"(
    #version 330 core
    in vec3 vColor;
    in vec2 vTexCoord;

    uniform sampler2D uTexture;
    uniform float uColorInfluence;
    out vec4 fragColor;

    void main()
    {
        vec3 texColor = texture(uTexture, vTexCoord).rgb;
        fragColor = vec4(mix(texColor, vColor, uColorInfluence), 1.0);
    }
)";

// Две текстуры смешиваются в пропорции uMix: 0 — первая, 1 — вторая.
const char* kMixedFragmentSource = R"(
    #version 330 core
    in vec2 vTexCoord;

    uniform sampler2D uTexture1;
    uniform sampler2D uTexture2;
    uniform float uMix;
    out vec4 fragColor;

    void main()
    {
        vec3 first = texture(uTexture1, vTexCoord).rgb;
        vec3 second = texture(uTexture2, vTexCoord).rgb;
        fragColor = vec4(mix(first, second, uMix), 1.0);
    }
)";

void PrintShaderLog(GLuint shader)
{
    GLint logLength = 0;
    glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength <= 1)
        return;

    std::vector<GLchar> log(static_cast<std::size_t>(logLength));
    GLsizei written = 0;
    glGetShaderInfoLog(shader, logLength, &written, log.data());
    std::cerr << "Shader log: " << log.data() << std::endl;
}

void PrintProgramLog(GLuint program)
{
    GLint logLength = 0;
    glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
    if (logLength <= 1)
        return;

    std::vector<GLchar> log(static_cast<std::size_t>(logLength));
    GLsizei written = 0;
    glGetProgramInfoLog(program, logLength, &written, log.data());
    std::cerr << "Program log: " << log.data() << std::endl;
}

GLuint CompileShader(GLenum type, const char* source)
{
    const GLuint shader = glCreateShader(type);
    if (shader == 0)
    {
        std::cerr << "could not create shader" << std::endl;
        return 0;
    }

    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE)
    {
        PrintShaderLog(shader);
        std::cerr << "shader compilation failed" << std::endl;
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}
} // namespace

ShaderProgram InitShader(ShaderKind kind)
{
    ShaderProgram result;

    const char* fragmentSource = kColorFragmentSource;
    if (kind == ShaderKind::Textured)
        fragmentSource = kTexturedFragmentSource;
    else if (kind == ShaderKind::MixedTextures)
        fragmentSource = kMixedFragmentSource;

    const GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, kVertexShaderSource);
    const GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, fragmentSource);
    if (vertexShader == 0 || fragmentShader == 0)
    {
        if (vertexShader != 0)
            glDeleteShader(vertexShader);
        if (fragmentShader != 0)
            glDeleteShader(fragmentShader);
        return result;
    }

    const GLuint program = glCreateProgram();
    if (program == 0)
    {
        std::cerr << "could not create shader program" << std::endl;
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return result;
    }

    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glLinkProgram(program);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE)
    {
        PrintProgramLog(program);
        std::cerr << "shader program linking failed" << std::endl;
        glDeleteProgram(program);
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        return result;
    }

    glDetachShader(program, vertexShader);
    glDetachShader(program, fragmentShader);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    result.id = program;
    result.uModel = glGetUniformLocation(program, "uModel");
    result.uView = glGetUniformLocation(program, "uView");
    result.uProjection = glGetUniformLocation(program, "uProjection");

    if (kind == ShaderKind::Textured)
    {
        result.uColorInfluence = glGetUniformLocation(program, "uColorInfluence");
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "uTexture"), 0);
    }
    else if (kind == ShaderKind::MixedTextures)
    {
        result.uMix = glGetUniformLocation(program, "uMix");
        glUseProgram(program);
        glUniform1i(glGetUniformLocation(program, "uTexture1"), 0);
        glUniform1i(glGetUniformLocation(program, "uTexture2"), 1);
    }
    glUseProgram(0);

    const bool uniformsOk =
        result.uModel != -1 && result.uView != -1 && result.uProjection != -1 &&
        (kind != ShaderKind::Textured || result.uColorInfluence != -1) &&
        (kind != ShaderKind::MixedTextures || result.uMix != -1);

    if (!uniformsOk)
    {
        std::cerr << "could not find required shader uniforms" << std::endl;
        ReleaseShader(result);
        return result;
    }

    return result;
}

void ReleaseShader(ShaderProgram& program)
{
    glUseProgram(0);
    if (program.id != 0)
        glDeleteProgram(program.id);
    program = ShaderProgram{};
}

void UseShader(const ShaderProgram& program, const Mat4& model, const Mat4& view, const Mat4& projection)
{
    glUseProgram(program.id);
    glUniformMatrix4fv(program.uModel, 1, GL_FALSE, model.m);
    glUniformMatrix4fv(program.uView, 1, GL_FALSE, view.m);
    glUniformMatrix4fv(program.uProjection, 1, GL_FALSE, projection.m);
}
