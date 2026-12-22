#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <optional>
#include <vector>

#include "Camera.h"
#include "GLUtils.h"
#include "Math3D.h"
#include "Model.h"
#include "ObjLoader.h"
#include "Shader.h"
#include "Texture.h"

namespace
{
constexpr unsigned kWindowWidth = 1280;
constexpr unsigned kWindowHeight = 720;

struct OrbitalBody
{
    float orbitRadius;
    float scale;
    float angle0;
    float orbitSpeed;
    float spin0;
    float spinSpeed;
};

constexpr std::array<OrbitalBody, 7> kOrbiters = {{
    // orbitR  scale  angle0  orbitSpd  spin0   spinSpd
    {  4.0f,  0.68f,  0.55f,   0.95f,   0.20f,   1.15f },
    {  5.2f,  0.48f,  2.55f,   0.80f,   1.10f,  -1.55f },
    {  6.4f,  0.85f,  1.15f,   0.68f,   2.00f,   0.90f },
    {  7.6f,  0.40f,  4.30f,   0.58f,   0.45f,   1.75f },
    {  8.8f,  0.58f,  5.55f,   0.50f,   2.70f,  -1.05f },
    { 10.0f,  0.76f,  0.10f,   0.44f,   3.30f,   1.35f },
    { 11.2f,  0.52f,  3.75f,   0.39f,   4.10f,  -0.80f },
}};

void printMeshInfo(const MeshData& mesh, const char* role)
{
    std::cout << "loaded OBJ (" << role << "): " << mesh.sourcePath << '\n'
              << "  vertices: " << mesh.vertices.size()
              << ", polygons (f): " << mesh.sourcePolygons
              << ", triangles: " << mesh.sourceTriangles << '\n'
              << "  texcoords: " << (mesh.hasTexCoords ? "yes" : "NO")
              << ", normals: " << (mesh.normalsFromFile ? "from file" : "computed") << '\n';
}

}

int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.stencilBits = 8;
    settings.antiAliasingLevel = 4;
    settings.majorVersion = 3;
    settings.minorVersion = 3;
    settings.attributeFlags = sf::ContextSettings::Attribute::Core;

    sf::Window window(sf::VideoMode({ kWindowWidth, kWindowHeight }), "LABA 13", sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    (void)window.setActive(true);

    glewExperimental = GL_TRUE;
    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK)
    {
        std::cerr << "glewInit failed: " << glewGetErrorString(glewStatus) << '\n';
        return 1;
    }
    for (int i = 0; i < 32 && glGetError() != GL_NO_ERROR; ++i) {}
    printGLInfo(window.getSettings(), window.getSize());

    unsigned windowWidth = kWindowWidth;
    unsigned windowHeight = kWindowHeight;
    glViewport(0, 0, static_cast<GLsizei>(windowWidth), static_cast<GLsizei>(windowHeight));

    // Шейдер
    ShaderProgram modelProgram = createProgramFromFiles("shaders/model.vert", "shaders/model.frag");
    if (modelProgram.id == 0)
    {
        std::cerr << "failed to create shader program\n";
        window.close();
        return 1;
    }

    const GLint uViewProjection = getUniformLocation(modelProgram, "uViewProjection");
    const GLint uTexture = getUniformLocation(modelProgram, "uTexture");
    const GLint uLightDir = getUniformLocation(modelProgram, "uLightDir");

    // Загрузка текстур и моделей из файлов
    Texture2D donutTexture = loadTexture2D("textures/donut.png");
    Texture2D cookieTexture = loadTexture2D("textures/cookie.png");

    MeshData donutMesh;
    MeshData cookieMesh;
    try
    {
        donutMesh = loadObjModel("models/donut.obj");
        cookieMesh = loadObjModel("models/star_cookie.obj");
    }
    catch (const std::exception& error)
    {
        std::cerr << "failed to load models: " << error.what() << '\n';
        destroyTexture(donutTexture);
        destroyTexture(cookieTexture);
        destroyProgram(modelProgram);
        window.close();
        return 1;
    }
    printMeshInfo(donutMesh, "central body");
    printMeshInfo(cookieMesh, "orbiting bodies, loaded once");

    if (donutTexture.id == 0 || cookieTexture.id == 0)
    {
        std::cerr << "failed to load textures\n";
        destroyTexture(donutTexture);
        destroyTexture(cookieTexture);
        destroyProgram(modelProgram);
        window.close();
        return 1;
    }

    // Загрузка геометрии
    ModelGpu donutGpu;
    ModelGpu cookieGpu;
    if (!donutGpu.upload(donutMesh) || !cookieGpu.upload(cookieMesh))
    {
        std::cerr << "failed to upload models to GPU\n";
        donutGpu.release();
        cookieGpu.release();
        destroyTexture(donutTexture);
        destroyTexture(cookieTexture);
        destroyProgram(modelProgram);
        window.close();
        return 1;
    }

    std::cout << "GPU upload: donut mesh uploaded once (" << donutGpu.getVertexCount() << " vertices, "
              << donutGpu.getTriangleCount() << " triangles); cookie mesh uploaded once ("
              << cookieGpu.getVertexCount() << " vertices, " << cookieGpu.getTriangleCount()
              << " triangles) and reused for " << kOrbiters.size() << " instances via instancing\n";

    glUseProgram(modelProgram.id);
    glUniform1i(uTexture, 0);
    glUseProgram(0);

    checkGLError("initialization");

    // Камера и главный цикл
    Camera camera;
    float simulationTime = 0.0f;

    std::cout << "\nControls:\n"
              << "  W/S — forward/back\n"
              << "  A/D — left/right, E/Q — up/down\n"
              << "  Arrow keys — rotate camera\n"
              << "  Esc — quit\n";

    bool running = true;
    bool dragging = false;
    sf::Mouse::Button dragButton = sf::Mouse::Button::Left;
    sf::Vector2i lastMouse{ 0, 0 };

    auto previousFrameTime = std::chrono::steady_clock::now();

    std::vector<Mat4> donutInstances(1);
    std::vector<Mat4> cookieInstances(kOrbiters.size());

    while (running && window.isOpen())
    {
        const auto now = std::chrono::steady_clock::now();
        float deltaSeconds = std::chrono::duration<float>(now - previousFrameTime).count();
        previousFrameTime = now;
        deltaSeconds = std::clamp(deltaSeconds, 0.0f, 0.1f);
        simulationTime += deltaSeconds;

        while (const std::optional<sf::Event> event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                running = false;
            }
            else if (const auto* resized = event->getIf<sf::Event::Resized>())
            {
                windowWidth = resized->size.x;
                windowHeight = resized->size.y;
                glViewport(0, 0, static_cast<GLsizei>(windowWidth), static_cast<GLsizei>(windowHeight));
            }
            else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code == sf::Keyboard::Key::Escape)
                    running = false;
            }
            else if (const auto* pressed = event->getIf<sf::Event::MouseButtonPressed>())
            {
                if (pressed->button == sf::Mouse::Button::Left || pressed->button == sf::Mouse::Button::Right)
                {
                    dragging = true;
                    dragButton = pressed->button;
                    lastMouse = pressed->position;
                }
            }
            else if (const auto* released = event->getIf<sf::Event::MouseButtonReleased>())
            {
                if (dragging && released->button == dragButton)
                    dragging = false;
            }
            else if (const auto* moved = event->getIf<sf::Event::MouseMoved>())
            {
                if (dragging)
                {
                    const float dx = static_cast<float>(moved->position.x - lastMouse.x);
                    const float dy = static_cast<float>(moved->position.y - lastMouse.y);
                    camera.addMouseLook(dx, dy);
                    lastMouse = moved->position;
                }
            }
        }

        const float forwardAxis = (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W) ? 1.0f : 0.0f) -
                                  (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S) ? 1.0f : 0.0f);
        const float rightAxis = (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D) ? 1.0f : 0.0f) -
                                (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A) ? 1.0f : 0.0f);
        const float upAxis = (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E) ? 1.0f : 0.0f) -
                             (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q) ? 1.0f : 0.0f);
        if (forwardAxis != 0.0f || rightAxis != 0.0f || upAxis != 0.0f)
            camera.move(forwardAxis, rightAxis, upAxis, deltaSeconds);

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))
            camera.addYaw(-camera.keyRotateSpeed * deltaSeconds);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right))
            camera.addYaw(camera.keyRotateSpeed * deltaSeconds);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))
            camera.addPitch(camera.keyRotateSpeed * deltaSeconds);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))
            camera.addPitch(-camera.keyRotateSpeed * deltaSeconds);

        const float aspect = windowHeight > 0 ? static_cast<float>(windowWidth) / static_cast<float>(windowHeight) : 1.0f;
        const Mat4 projection = perspective(camera.fovY, aspect, camera.nearPlane, camera.farPlane);
        const Mat4 view = camera.viewMatrix();
        const Mat4 viewProjection = projection * view;

        glViewport(0, 0, static_cast<GLsizei>(windowWidth), static_cast<GLsizei>(windowHeight));
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Отрисовка сцены
        glEnable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glDisable(GL_BLEND);

        glUseProgram(modelProgram.id);
        glUniformMatrix4fv(uViewProjection, 1, GL_FALSE, viewProjection.data());
        glUniform3f(uLightDir, 0.42f, 0.84f, 0.52f);
        glActiveTexture(GL_TEXTURE0);

        // Центральный объект
        {
            donutInstances[0] = rotateY(simulationTime * 0.38f) * scale(2.15f);
            glBindTexture(GL_TEXTURE_2D, donutTexture.id);
            donutGpu.draw(donutInstances);
        }

        // Объекты на орбите
        {
            for (std::size_t i = 0; i < kOrbiters.size(); ++i)
            {
                const OrbitalBody& body = kOrbiters[i];
                const float orbitAngle = body.angle0 + simulationTime * body.orbitSpeed;
                const Vec3 orbitPosition{ std::cos(orbitAngle) * body.orbitRadius, 0.0f, std::sin(orbitAngle) * body.orbitRadius };

                const float spinAngle = body.spin0 + simulationTime * body.spinSpeed;
                // перемещение по орбите * вращение вокруг собственной оси * масштаб
                cookieInstances[i] = translate(orbitPosition) * rotateY(spinAngle) * scale(body.scale);
            }

            glBindTexture(GL_TEXTURE_2D, cookieTexture.id);
            cookieGpu.draw(cookieInstances);
        }
        glBindTexture(GL_TEXTURE_2D, 0);

        window.display();
    }

    // Освобождение ресурсов
    (void)window.setActive(true);
    donutGpu.release();
    cookieGpu.release();
    destroyTexture(donutTexture);
    destroyTexture(cookieTexture);
    destroyProgram(modelProgram);

    std::cout << "resources after cleanup: live shader programs = " << liveProgramCount() << ", GPU buffers freed\n";
    checkGLError("cleanup");

    window.close();
    return liveProgramCount() == 0 ? 0 : 1;
}
