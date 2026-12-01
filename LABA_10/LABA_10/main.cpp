#include <GL/glew.h>
#include <SFML/Window.hpp>
#include <iostream>
#include <optional>
#include "GLUtils.h"
#include "Shader.h"
#include "Triangle.h"

int main()
{
    // Настройки контекста OpenGL: нужен буфер глубины
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.stencilBits = 8;
    settings.antiAliasingLevel = 0;

    // Создаём окно и активируем в нём контекст OpenGL
    sf::Window window(sf::VideoMode({ 600, 600 }), "My OpenGL window",
                      sf::Style::Default, sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    (void)window.setActive(true);
    checkOpenGLerror("window creation");

    // Инициализируем GLEW (загружаем функции OpenGL)
    glewExperimental = GL_TRUE;
    GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK)
    {
        std::cerr << "glewInit failed: " << glewGetErrorString(glewStatus) << std::endl;
        return 1;
    }
    // GLEW при инициализации может оставить GL_INVALID_ENUM —
    // сбрасываем накопленную ошибку, чтобы она не мешала дальнейшим проверкам
    for (int i = 0; i < 32 && glGetError() != GL_NO_ERROR; ++i) {}

    // Инициализация ресурсов: шейдеры и вершинный буфер
    ShaderProgram program = InitShader();
    TriangleScene scene;
    InitVBO(scene);

    // Главный цикл: рисуем, пока окно открыто
    bool running = true;
    while (running && window.isOpen())
    {
        // Обрабатываем события окна
        while (const std::optional<sf::Event> event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                running = false;
        }

        // Чёрный фон
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        checkOpenGLerror("glClear");

        // Рисуем треугольник
        Draw(program, scene);

        // Показываем готовый кадр
        window.display();
    }

    // Освобождение ресурсов, пока контекст OpenGL ещё активен
    if (!window.setActive(true))
        std::cerr << "could not activate OpenGL context" << std::endl;
    ReleaseShader(program);
    ReleaseVBO(scene);

    // Теперь окно можно закрыть
    window.close();

    return 0;
}
