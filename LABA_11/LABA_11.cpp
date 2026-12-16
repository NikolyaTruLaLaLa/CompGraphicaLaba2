#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <iostream>
#include <optional>
#include "GLUtils.h"
#include "Shader.h"
#include "Shape.h"

namespace
{
constexpr unsigned kWindowWidth = 900;
constexpr unsigned kWindowHeight = 900;

// Три строки окна - три способа закрашивания (сверху вниз)
constexpr GLfloat kRowOffsetY[3] = { 0.62f, 0.0f, -0.62f };

// Три столбца - три фигуры (слева направо)
constexpr GLfloat kColumnOffsetX[3] = { -0.62f, 0.0f, 0.62f };

constexpr ShadingMode kModes[3] = {
    ShadingMode::Constant,
    ShadingMode::Uniform,
    ShadingMode::Gradient,
};

struct ShapeInfo
{
    ShapeKind kind;
    GLfloat color[3]; // цвет, который передаётся через uniform
};

constexpr ShapeInfo kShapes[3] = {
    { ShapeKind::Quad,     { 0.95f, 0.72f, 0.15f } },
    { ShapeKind::Fan,      { 0.15f, 0.80f, 0.75f } },
    { ShapeKind::Pentagon, { 0.85f, 0.30f, 0.75f } },
};

// Рисует все три фигуры всеми тремя способами закрашивания
void DrawScene(const ShaderProgram (&programs)[3], const ShapeScene& scene)
{
    for (int row = 0; row < 3; ++row)
    {
        const ShaderProgram& program = programs[row];

        for (int column = 0; column < 3; ++column)
        {
            const ShapeInfo& shape = kShapes[column];

            // Ставим фигуру в нужную ячейку окна
            SetUniformOffset(program, kColumnOffsetX[column], kRowOffsetY[row]);

            // В режиме uniform цвет каждой фигуры задаётся из основной программы
            if (kModes[row] == ShadingMode::Uniform)
                SetUniformColor(program, shape.color[0], shape.color[1], shape.color[2]);

            DrawShape(program, scene, shape.kind);
        }
    }
}
} // namespace

int main()
{
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.stencilBits = 8;
    settings.antiAliasingLevel = 0;

    sf::Window window(sf::VideoMode({ kWindowWidth, kWindowHeight }), "LABA 11", sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    (void)window.setActive(true);
    checkOpenGLerror("window creation");

    glewExperimental = GL_TRUE;
    GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK)
    {
        std::cerr << "glewInit failed: " << glewGetErrorString(glewStatus) << std::endl;
        return 1;
    }
    for (int i = 0; i < 32 && glGetError() != GL_NO_ERROR; ++i) {}

    // Для каждого способа закрашивания собираем свою шейдерную программу
    ShaderProgram programs[3];
    for (int i = 0; i < 3; ++i)
    {
        programs[i] = InitShader(kModes[i]);
        if (programs[i].id == 0)
            std::cerr << "could not init shader program (" << ShadingModeName(kModes[i]) << ")" << std::endl;
    }

    // Геометрия всех фигур лежит в одном VBO
    ShapeScene scene;
    InitShapes(scene);

    std::cout << "Rows (top to bottom):" << std::endl;
    std::cout << "  1. constant color set in the fragment shader" << std::endl;
    std::cout << "  2. constant color passed from the program via uniform" << std::endl;
    std::cout << "  3. gradient (per-vertex colors, interpolated)" << std::endl;
    std::cout << "Columns (left to right): quad, fan, regular pentagon" << std::endl;
    std::cout << "Press Escape to quit" << std::endl;

    // Главный цикл
    bool running = true;
    while (running && window.isOpen())
    {
        while (const std::optional<sf::Event> event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                running = false;
            else if (const auto* resized = event->getIf<sf::Event::Resized>())
                glViewport(0, 0, static_cast<GLsizei>(resized->size.x), static_cast<GLsizei>(resized->size.y));
            else if (event->is<sf::Event::KeyPressed>() &&
                     event->getIf<sf::Event::KeyPressed>()->code == sf::Keyboard::Key::Escape)
                running = false;
        }

        glClearColor(0.08f, 0.09f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        checkOpenGLerror("glClear");

        DrawScene(programs, scene);
        window.display();
    }

    if (!window.setActive(true))
        std::cerr << "could not activate OpenGL context" << std::endl;

    for (ShaderProgram& program : programs)
        ReleaseShader(program);
    ReleaseShapes(scene);

    window.close();
    return 0;
}
