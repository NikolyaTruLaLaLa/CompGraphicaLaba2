#include <GL/glew.h>
#include <SFML/System/Clock.hpp>
#include <SFML/Window.hpp>

#include <algorithm>
#include <iostream>
#include <optional>

#include "GLUtils.h"
#include "Matrix.h"
#include "Shader.h"
#include "Shape.h"
#include "Texture.h"

namespace
{
constexpr unsigned int kWindowWidth = 900;
constexpr unsigned int kWindowHeight = 900;

// Камера смотрит вдоль оси -Z из точки (0, 0, kCameraZ).
constexpr float kCameraZ = 6.0f;
constexpr float kFovY = 45.0f;
constexpr float kNearZ = 0.1f;
constexpr float kFarZ = 100.0f;

// Центры четырёх объектов сцены (сетка 2x2).
constexpr float kTetraBaseX = -1.25f;
constexpr float kTetraBaseY = 1.25f;
constexpr float kTexturedCubeX = 1.25f;
constexpr float kTexturedCubeY = 1.25f;
constexpr float kMixedCubeX = -1.25f;
constexpr float kMixedCubeY = -1.25f;
constexpr float kCircleX = 1.25f;
constexpr float kCircleY = -1.25f;

constexpr float kCubeHalfSize = 0.5f;
constexpr float kCircleRadius = 0.62f;
constexpr int kCircleSegments = 72;

// Скорости изменения параметров при удержании клавиш.
constexpr float kMoveSpeed = 1.5f;   // единиц в секунду
constexpr float kColorSpeed = 1.0f;  // доля влияния цвета в секунду
constexpr float kMixSpeed = 1.0f;    // доля смешивания текстур в секунду
constexpr float kScaleSpeed = 1.0f;  // масштаб круга в секунду

constexpr float kMaxTetraOffset = 1.2f;
constexpr float kMinCircleScale = 0.3f;
constexpr float kMaxCircleScale = 1.8f;

struct SceneState
{
    Vec3 tetraOffset;
    float colorInfluence = 1.0f;
    float mixRatio = 0.5f;
    float circleScaleX = 1.0f;
    float circleScaleY = 1.0f;
};

// Обрабатывает удерживаемые клавиши.
void UpdateInput(SceneState& state, float dt)
{
    const float move = kMoveSpeed * dt;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))  state.tetraOffset.x -= move;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) state.tetraOffset.x += move;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))  state.tetraOffset.y -= move;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))    state.tetraOffset.y += move;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q))     state.tetraOffset.z -= move;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E))     state.tetraOffset.z += move;

    const float adjust = kColorSpeed * dt;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Z)) state.colorInfluence -= adjust;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::X)) state.colorInfluence += adjust;

    const float mix = kMixSpeed * dt;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::C)) state.mixRatio -= mix;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::V)) state.mixRatio += mix;

    const float scale = kScaleSpeed * dt;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) state.circleScaleX -= scale;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) state.circleScaleX += scale;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) state.circleScaleY -= scale;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) state.circleScaleY += scale;

    state.tetraOffset.x = std::clamp(state.tetraOffset.x, -kMaxTetraOffset, kMaxTetraOffset);
    state.tetraOffset.y = std::clamp(state.tetraOffset.y, -kMaxTetraOffset, kMaxTetraOffset);
    state.tetraOffset.z = std::clamp(state.tetraOffset.z, -kMaxTetraOffset, kMaxTetraOffset);
    state.colorInfluence = std::clamp(state.colorInfluence, 0.0f, 1.0f);
    state.mixRatio = std::clamp(state.mixRatio, 0.0f, 1.0f);
    state.circleScaleX = std::clamp(state.circleScaleX, kMinCircleScale, kMaxCircleScale);
    state.circleScaleY = std::clamp(state.circleScaleY, kMinCircleScale, kMaxCircleScale);
}

void DrawScene(const ShaderProgram& colorShader,
               const ShaderProgram& texturedShader,
               const ShaderProgram& mixedShader,
               const Mesh& tetrahedron,
               const Mesh& texturedCube,
               const Mesh& mixedCube,
               const Mesh& circle,
               GLuint checkerTexture,
               GLuint brickTexture,
               GLuint stripesTexture,
               const SceneState& state,
               const Mat4& view,
               const Mat4& projection)
{
    // 1. Градиентный тетраэдр: сдвиг вдоль осей + фиксированный поворот,
    // чтобы были видны две грани и ребро между ними.
    const Mat4 tetraModel = Multiply(
        TranslationMatrix(kTetraBaseX + state.tetraOffset.x,
                          kTetraBaseY + state.tetraOffset.y,
                          state.tetraOffset.z),
        Multiply(RotationYMatrix(35.0f), RotationXMatrix(-25.0f)));
    UseShader(colorShader, tetraModel, view, projection);
    DrawMesh(tetrahedron);

    // 2. Кубик с текстурой и градиентом цветов вершин: по умолчанию включён
    // градиент, как у градиентного кубика из примера; клавишами Z/X его влияние
    // уменьшается до чистой текстуры и возвращается обратно.
    const Mat4 texturedCubeModel = Multiply(
        TranslationMatrix(kTexturedCubeX, kTexturedCubeY, 0.0f),
        Multiply(RotationXMatrix(35.264f), RotationYMatrix(-45.0f)));
    UseShader(texturedShader, texturedCubeModel, view, projection);
    glUniform1f(texturedShader.uColorInfluence, state.colorInfluence);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, checkerTexture);
    DrawMesh(texturedCube);

    // 3. Кубик со смешиванием двух текстур.
    const Mat4 mixedCubeModel = Multiply(
        TranslationMatrix(kMixedCubeX, kMixedCubeY, 0.0f),
        Multiply(RotationYMatrix(-35.0f), RotationXMatrix(25.0f)));
    UseShader(mixedShader, mixedCubeModel, view, projection);
    glUniform1f(mixedShader.uMix, state.mixRatio);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, brickTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, stripesTexture);
    DrawMesh(mixedCube);

    // 4. Градиентный круг: масштабируется по X и Y.
    const Mat4 circleModel = Multiply(
        TranslationMatrix(kCircleX, kCircleY, 0.0f),
        ScaleMatrix(state.circleScaleX, state.circleScaleY, 1.0f));
    UseShader(colorShader, circleModel, view, projection);
    DrawMesh(circle);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, 0);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}
} // namespace

int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Attribute::Core;

    sf::Window window(sf::VideoMode({ kWindowWidth, kWindowHeight }), "LABA 12",
                      sf::Style::Default, sf::State::Windowed, settings);
    if (!window.isOpen())
    {
        std::cerr << "could not create window" << std::endl;
        return 1;
    }

    const sf::ContextSettings actual = window.getSettings();
    const bool versionOk = actual.majorVersion > 3 ||
                           (actual.majorVersion == 3 && actual.minorVersion >= 3);
    const bool coreOk = (actual.attributeFlags & sf::ContextSettings::Attribute::Core) != 0;
    if (!versionOk || !coreOk)
    {
        std::cerr << "OpenGL 3.3 Core is required" << std::endl;
        return 1;
    }

    window.setVerticalSyncEnabled(true);
    if (!window.setActive(true))
    {
        std::cerr << "could not activate OpenGL context" << std::endl;
        return 1;
    }

    glewExperimental = GL_TRUE;
    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK)
    {
        std::cerr << "glewInit failed: " << glewGetErrorString(glewStatus) << std::endl;
        return 1;
    }
    while (glGetError() != GL_NO_ERROR) {}

    const sf::Vector2u initialSize = window.getSize();
    glViewport(0, 0, static_cast<GLsizei>(initialSize.x), static_cast<GLsizei>(initialSize.y));
    glEnable(GL_DEPTH_TEST);

    ShaderProgram colorShader = InitShader(ShaderKind::Color);
    ShaderProgram texturedShader = InitShader(ShaderKind::Textured);
    ShaderProgram mixedShader = InitShader(ShaderKind::MixedTextures);
    if (colorShader.id == 0 || texturedShader.id == 0 || mixedShader.id == 0)
    {
        std::cerr << "could not initialize shaders" << std::endl;
        ReleaseShader(colorShader);
        ReleaseShader(texturedShader);
        ReleaseShader(mixedShader);
        return 1;
    }

    Mesh tetrahedron;
    Mesh texturedCube;
    Mesh mixedCube;
    Mesh circle;
    InitMesh(tetrahedron, BuildTetrahedron());
    InitMesh(texturedCube, BuildCube(kCubeHalfSize, true));
    InitMesh(mixedCube, BuildCube(kCubeHalfSize, false));
    InitMesh(circle, BuildGradientCircle(kCircleRadius, kCircleSegments));

    GLuint checkerTexture = CreateCheckerTexture(256);
    GLuint brickTexture = CreateBrickTexture(256);
    GLuint stripesTexture = CreateStripesTexture(256);

    const Mat4 view = TranslationMatrix(0.0f, 0.0f, -kCameraZ);

    SceneState state;

    std::cout << "LABA 12 controls:\n"
              << "  Tetrahedron move: arrows (X/Y), Q/E (Z)\n"
              << "  Textured cube color influence: Z (texture) / X (gradient)\n"
              << "  Two-texture cube mix: C / V\n"
              << "  Circle scale X: A / D, scale Y: S / W\n"
              << "  Esc - quit\n";

    sf::Clock clock;
    bool running = true;
    while (running && window.isOpen())
    {
        while (const std::optional<sf::Event> event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                running = false;
            }
            else if (const auto* resized = event->getIf<sf::Event::Resized>())
            {
                glViewport(0, 0, static_cast<GLsizei>(resized->size.x),
                           static_cast<GLsizei>(resized->size.y));
            }
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::Escape)
                    running = false;
            }
        }

        const float dt = std::min(clock.restart().asSeconds(), 0.1f);
        UpdateInput(state, dt);

        const sf::Vector2u size = window.getSize();
        if (size.x == 0 || size.y == 0)
            continue;

        const Mat4 projection = PerspectiveMatrix(
            kFovY, static_cast<float>(size.x) / static_cast<float>(size.y), kNearZ, kFarZ);

        glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        DrawScene(colorShader, texturedShader, mixedShader,
                  tetrahedron, texturedCube, mixedCube, circle,
                  checkerTexture, brickTexture, stripesTexture,
                  state, view, projection);

        checkOpenGLerror("draw");
        window.display();
    }

    if (!window.setActive(true))
        std::cerr << "could not activate OpenGL context before cleanup" << std::endl;

    ReleaseTexture(checkerTexture);
    ReleaseTexture(brickTexture);
    ReleaseTexture(stripesTexture);
    ReleaseMesh(tetrahedron);
    ReleaseMesh(texturedCube);
    ReleaseMesh(mixedCube);
    ReleaseMesh(circle);
    ReleaseShader(colorShader);
    ReleaseShader(texturedShader);
    ReleaseShader(mixedShader);
    checkOpenGLerror("cleanup");

    window.close();
    return 0;
}
