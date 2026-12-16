#ifndef NOMINMAX
#define NOMINMAX // иначе windows.h определит min/max и сломает std::min/std::max
#endif

#include <GL/glew.h> // подключать до любых других заголовков OpenGL
#include <windows.h> // нужен для wglew.h
#include <GL/wglew.h> // WGL-расширения: проверка интервала вертикальной синхронизации

#include <SFML/Window.hpp>

#include "GLUtils.h"
#include "Geometry.h"
#include "Shader.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// -----------------------------------------------------------------------------
// Лабораторная работа 11, этапы 0-4.
//
// Этап 0 (каркас): окно, контекст OpenGL 3.3 Core, GLEW, шейдерная программа
// из файлов, главный цикл, проверка ошибок.
//
// Этап 1 (задание 1): три фигуры на экране, собранные вручную из вершин.
//   * четырёхугольник   — 4 точки, 2 треугольника, 6 вершин, GL_TRIANGLES;
//   * правильный пятиугольник — вершины по формуле, 3 треугольника из P0;
//   * веер — двумя способами: GL_TRIANGLE_FAN и явным списком треугольников.
//
// Этап 2 (задание 2): плоское закрашивание цветом-константой во фрагментном
// шейдере. Все фигуры одного цвета, поменять цвет можно только правкой шейдера.
//
// Этап 3 (задание 3): плоское закрашивание цветом из uniform. Программа перед
// каждым draw-вызовом отправляет в шейдер цвет фигуры через glUniform3f, поэтому
// фигуры можно красить по-разному, не трогая шейдер.
//
// Этап 4 (задание 4): градиентное закрашивание. Цвет — это второй атрибут
// вершины (location = 1), поэтому растеризатор интерполирует его между
// вершинами треугольника. Данные разложены по видеопамяти двумя способами,
// между ними переключает клавиша B:
//   * interleaved — позиция и цвет в одном VBO;
//   * separate    — два VBO: поток позиций и поток цветов.
//
// Клавиши:
//   Esc        — выход;
//   1 / 2 / 3  — режим закрашивания: константа в шейдере / uniform / градиент;
//   C          — следующая палитра (только для режима uniform);
//   B          — раскладка вершинных данных: interleaved / separate;
//   [ и ]      — уменьшить/вернуть количество вершин в glDrawArrays
//                (эксперимент задания 1: видно, как фигура обрезается);
//   L          — каркасный режим (glPolygonMode), видно разбиение на треугольники;
//   R          — сбросить количество вершин;
//   S          — сохранить кадр в screenshot.bmp (glReadPixels, для отчёта);
//   P          — перечитать шейдеры с диска (эксперимент задания 2 с цветом);
//   V          — вертикальная синхронизация вкл/выкл (видно по FPS).
//
// Этап 5 (сведение): все режимы в одном приложении, переключение клавишами,
// проверка освобождения GL-объектов на выходе (счётчики VAO/VBO/программ
// печатаются в конце и должны быть нулевыми).
// -----------------------------------------------------------------------------

namespace
{
constexpr unsigned int kWindowWidth  = 900;
constexpr unsigned int kWindowHeight = 600;

// Параметры фигур (меняются в одном месте, а не размазаны по коду).
constexpr float kPentagonRadius = 0.36f;
constexpr float kFanRadius      = 0.32f;
constexpr float kFanStartAngle  = 90.0f;   // веер начинается сверху
constexpr float kFanSweep       = 270.0f;  // и занимает три четверти круга
constexpr int   kFanSegments    = 10;      // столько треугольников в веере
constexpr int   kShapeCount     = 4;       // четырёхугольник, пятиугольник, 2 веера

// Цвет в диапазоне 0..1, как его ждёт glUniform3f.
struct Rgb
{
    float r;
    float g;
    float b;
};

// Три палитры по числу фигур: переключение клавишей C показывает, что цвет
// задаётся состоянием программы и не требует перекомпиляции шейдеров.
constexpr Rgb kPalettes[3][kShapeCount] = {
    // тёплая
    {{0.95f, 0.55f, 0.15f}, {0.95f, 0.80f, 0.25f}, {0.85f, 0.30f, 0.25f}, {0.75f, 0.20f, 0.45f}},
    // холодная
    {{0.20f, 0.55f, 0.95f}, {0.20f, 0.80f, 0.75f}, {0.45f, 0.75f, 0.30f}, {0.55f, 0.40f, 0.90f}},
    // нейтральная
    {{0.85f, 0.85f, 0.88f}, {0.65f, 0.67f, 0.72f}, {0.45f, 0.48f, 0.55f}, {0.28f, 0.31f, 0.38f}},
};
constexpr const char* kPaletteNames[] = {"warm", "cool", "neutral"};
constexpr std::size_t kPaletteCount   = sizeof(kPaletteNames) / sizeof(kPaletteNames[0]);

// Режим закрашивания: своя шейдерная программа и свой способ задать цвет.
struct ShadingMode
{
    const char* name;
    const char* vertexPath;
    const char* fragmentPath;
    bool usesColorUniform;   // true — цвет приходит через glUniform3f
    bool usesVertexColor;    // true — цвет приходит из атрибута вершины (градиент)
    ShaderProgram program;
    GLint colorLocation = -1; // адрес uniform uColor (только для режима uniform)
};

std::vector<ShadingMode> createModes()
{
    return {
        {"flat constant", "shaders/flat_color.vert", "shaders/flat_color.frag", false, false},
        {"flat uniform", "shaders/uniform_color.vert", "shaders/uniform_color.frag", true, false},
        {"gradient (vertex colour)", "shaders/gradient.vert", "shaders/gradient.frag", false, true},
    };
}

// Собирает (или пересобирает) программу режима. Старая программа остаётся
// рабочей, пока новая не собрана успешно, поэтому ошибка в шейдере не роняет
// приложение.
bool buildModeProgram(ShadingMode& mode)
{
    ShaderProgram fresh = createProgramFromFiles(mode.vertexPath, mode.fragmentPath);
    if (fresh.id == 0)
        return false;

    GLint colorLocation = -1;
    if (mode.usesColorUniform)
    {
        // Адрес uniform ищется один раз после линковки. Если имя опечатано или
        // переменная не использована в шейдере (компилятор её выбросил),
        // glGetUniformLocation вернёт -1 — это надо проверять всегда.
        colorLocation = glGetUniformLocation(fresh.id, "uColor");
        if (colorLocation == -1)
        {
            std::cerr << "uniform 'uColor' not found in " << mode.fragmentPath
                      << " (переменная не используется в шейдере?)\n";
            destroyProgram(fresh);
            return false;
        }
    }

    destroyProgram(mode.program);
    mode.program       = fresh;
    mode.colorLocation = colorLocation;
    return true;
}

// Раскладка 2x2: левый верх — четырёхугольник, правый верх — пятиугольник,
// левый низ — веер-«фан», правый низ — тот же веер списком треугольников.
std::vector<std::unique_ptr<Shape>> createShapes()
{
    std::vector<std::unique_ptr<Shape>> shapes;

    // 1. Четырёхугольник: 4 вершины, разбитые на 2 треугольника.
    shapes.push_back(
        std::make_unique<Shape>("quadrilateral", GL_TRIANGLES, quadrilateralVertices()));

    // 2. Правильный пятиугольник: 5 вершин на окружности с шагом 72 градуса,
    //    треугольники строятся из вершины P0.
    shapes.push_back(std::make_unique<Shape>(
        "pentagon", GL_TRIANGLES,
        regularPentagonVertices({0.52f, 0.45f}, kPentagonRadius, 90.0f)));

    // 3. Веер через GL_TRIANGLE_FAN: общая центральная вершина + точки дуги.
    shapes.push_back(std::make_unique<Shape>(
        "fan (GL_TRIANGLE_FAN)", GL_TRIANGLE_FAN,
        fanAsTriangleFan({-0.52f, -0.45f}, kFanRadius, kFanSegments, kFanStartAngle, kFanSweep)));

    // 4. Тот же веер явным списком треугольников для GL_TRIANGLES.
    //    Картинка одинаковая, но вершин в три раза больше.
    shapes.push_back(std::make_unique<Shape>(
        "fan (GL_TRIANGLES list)", GL_TRIANGLES,
        fanAsTriangleList({0.52f, -0.45f}, kFanRadius, kFanSegments, kFanStartAngle, kFanSweep)));

    return shapes;
}

void printShapeInfo(const std::vector<std::unique_ptr<Shape>>& shapes)
{
    std::cout << "--- shapes ---\n";
    for (const auto& shape : shapes)
    {
        std::cout << "  " << shape->name() << ": " << primitiveName(shape->primitive())
                  << ", vertices " << shape->vertexCount() << ", triangles "
                  << shape->triangleCount() << '\n';
    }
    std::cout << "-------------\n";
}
} // namespace

int main()
{
    // Логи должны появляться сразу, даже если поток вывода перенаправлен
    // в файл: иначе при аварийном завершении буфер теряется.
    std::cout << std::unitbuf;

    // --- 1. Окно и контекст OpenGL 3.3 Core ---------------------------------
    sf::ContextSettings settings;
    settings.depthBits         = 24;
    settings.stencilBits       = 8;
    settings.antiAliasingLevel = 4;
    settings.majorVersion      = 3;
    settings.minorVersion      = 3;
    settings.attributeFlags    = sf::ContextSettings::Attribute::Core;

    sf::Window window(sf::VideoMode({kWindowWidth, kWindowHeight}),
                      "LABA 11 - Stage 3: flat colour via uniform", sf::Style::Default,
                      sf::State::Windowed, settings);

    if (!window.isOpen())
    {
        std::cerr << "could not create window\n";
        return 1;
    }

    // Драйвер мог не дать запрошенный контекст и молча выдать более старый
    // (например, 1.1). Проверяем фактические параметры, а не только запрос:
    // иначе программа упадёт позже на непонятной ошибке.
    const sf::ContextSettings actualSettings = window.getSettings();
    const bool versionOk = actualSettings.majorVersion > 3 ||
                           (actualSettings.majorVersion == 3 && actualSettings.minorVersion >= 3);
    const bool coreOk = (actualSettings.attributeFlags & sf::ContextSettings::Attribute::Core) != 0;
    if (!versionOk || !coreOk)
    {
        std::cerr << "driver created OpenGL " << actualSettings.majorVersion << '.'
                  << actualSettings.minorVersion << (coreOk ? " Core" : " Compatibility")
                  << ", but 3.3 Core is required\n";
        return 1;
    }

    window.setVerticalSyncEnabled(true);

    if (!window.setActive(true))
    {
        std::cerr << "could not activate OpenGL context\n";
        return 1;
    }

    // --- 2. Инициализация GLEW ----------------------------------------------
    // GLEW загружает адреса функций OpenGL 2.0+, которых нет в opengl32.dll.
    glewExperimental = GL_TRUE; // для core-профиля, иначе часть функций не найдётся
    const GLenum glewStatus = glewInit();
    if (glewStatus != GLEW_OK)
    {
        std::cerr << "glewInit failed: " << glewGetErrorString(glewStatus) << '\n';
        return 1;
    }

    // GLEW при инициализации в core-профиле может оставить GL_INVALID_ENUM:
    // сбрасываем накопленную ошибку, чтобы она не всплыла позже.
    while (glGetError() != GL_NO_ERROR) {}
    checkGLError("glewInit");
    std::cout << "GLEW " << glewGetString(GLEW_VERSION) << " initialized\n";

    // --- 3. Сведения о контексте и viewport ---------------------------------
    const sf::Vector2u size = window.getSize();
    glViewport(0, 0, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y));
    printGLInfo(window.getSettings(), size);

    // --- 4. Режимы закрашивания ---------------------------------------------
    std::vector<ShadingMode> modes = createModes();
    std::cout << "--- shading modes ---\n";
    for (std::size_t i = 0; i < modes.size(); ++i)
    {
        ShadingMode& mode = modes[i];
        if (!buildModeProgram(mode))
        {
            std::cerr << "could not build shading mode '" << mode.name << "'\n";
            return 1;
        }
        std::cout << "  [" << i + 1 << "] " << mode.name << ": program id = " << mode.program.id;
        if (mode.usesColorUniform)
            std::cout << ", uniform 'uColor' location = " << mode.colorLocation;
        else if (mode.usesVertexColor)
            std::cout << ", colour from vertex attribute (location = 1)";
        else
            std::cout << ", colour is a constant in the shader";
        std::cout << '\n';
    }
    std::cout << "---------------------\n";

    // --- 5. Геометрия -------------------------------------------------------
    std::vector<std::unique_ptr<Shape>> shapes = createShapes();
    printShapeInfo(shapes);

    for (const auto& shape : shapes)
    {
        if (!shape->upload())
        {
            std::cerr << "could not upload vertices of '" << shape->name() << "'\n";
            return 1;
        }
    }
    checkGLError("shape upload");

    // Минимальное число вершин среди фигур ограничивает, насколько можно
    // уменьшить счётчик в glDrawArrays.
    GLsizei minVertexCount = shapes.front()->vertexCount();
    for (const auto& shape : shapes)
        minVertexCount = std::min(minVertexCount, shape->vertexCount());

    // --- 6. Главный цикл ----------------------------------------------------
    bool running = true;

    std::size_t currentMode  = 2; // 0 — константа, 1 — uniform, 2 — градиент (этап 4)
    std::size_t paletteIndex = 0;
    VertexLayout layout = VertexLayout::Interleaved;
    int vertexOffset = 0; // 0 — рисуем все вершины; отрицательное значение обрезает фигуры
    bool wireframe   = false;
    bool vsync       = true;
    bool saveFrame   = false; // запрос на сохранение кадра (выполняется после отрисовки)

    const auto updateTitle = [&]() {
        std::string title = "LABA 11 - Stage 4: vertex colour gradient";
        title += std::string(" | mode: ") + modes[currentMode].name;
        if (modes[currentMode].usesColorUniform)
            title += std::string(" | palette: ") + kPaletteNames[paletteIndex];
        title += std::string(" | vertices: ") + vertexLayoutName(layout);
        title += " | count offset: " + std::to_string(vertexOffset);
        title += vsync ? " | vsync: on" : " | vsync: off";
        if (wireframe)
            title += " | wireframe";
        window.setTitle(title);
    };
    updateTitle();

    std::cout << "vertex layout: " << vertexLayoutName(layout) << " (switch with B)\n";
    std::cout << "controls: Esc - quit, 1/2/3 - shading mode, C - palette, B - vertex layout, "
                 "V - vsync, [ ] - count, L - wireframe, R - reset, S - screenshot, "
                 "P - reload shaders\n";

    auto lastFpsTime          = std::chrono::steady_clock::now();
    unsigned int framesInSecond = 0;
    unsigned long long totalFrames = 0;

    while (running && window.isOpen())
    {
        while (const std::optional event = window.pollEvent())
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
                switch (key->code)
                {
                    case sf::Keyboard::Key::Escape:
                        running = false;
                        break;

                    case sf::Keyboard::Key::Num1:
                    case sf::Keyboard::Key::Num2:
                    case sf::Keyboard::Key::Num3:
                    {
                        // 1 — цвет-константа в шейдере (этап 2),
                        // 2 — плоский цвет через uniform (этап 3),
                        // 3 — градиент по цветам вершин (этап 4).
                        if (key->code == sf::Keyboard::Key::Num1)
                            currentMode = 0;
                        else if (key->code == sf::Keyboard::Key::Num2)
                            currentMode = 1;
                        else
                            currentMode = 2;
                        updateTitle();
                        std::cout << "shading mode: " << modes[currentMode].name << '\n';
                        break;
                    }

                    case sf::Keyboard::Key::V:
                        // Синхронизация ограничивает частоту кадров частотой
                        // монитора: с ней FPS около 60, без неё — заметно больше
                        // (если оконный менеджер не ограничивает обмен кадров сам).
                        vsync = !vsync;
                        window.setVerticalSyncEnabled(vsync);
                        updateTitle();
                        std::cout << "vsync: " << (vsync ? "on" : "off");
                        // Проверяем, что драйвер действительно поменял интервал
                        // обмена: 1 — синхронизация включена, 0 — выключена.
                        if (WGLEW_EXT_swap_control)
                            std::cout << ", swap interval = " << wglGetSwapIntervalEXT();
                        std::cout << '\n';
                        break;

                    case sf::Keyboard::Key::B:
                        layout = (layout == VertexLayout::Interleaved) ? VertexLayout::Separate
                                                                       : VertexLayout::Interleaved;
                        updateTitle();
                        std::cout << "vertex layout: " << vertexLayoutName(layout) << '\n';
                        break;

                    case sf::Keyboard::Key::C:
                        paletteIndex = (paletteIndex + 1) % kPaletteCount;
                        updateTitle();
                        std::cout << "palette: " << kPaletteNames[paletteIndex] << '\n';
                        break;

                    case sf::Keyboard::Key::LBracket:
                        // Нельзя уйти в минус: glDrawArrays с отрицательным count — ошибка.
                        vertexOffset = std::max(vertexOffset - 1, -static_cast<int>(minVertexCount));
                        std::cout << "glDrawArrays count offset: " << vertexOffset << '\n';
                        updateTitle();
                        break;

                    case sf::Keyboard::Key::RBracket:
                        // Больше вершин, чем есть в буфере, рисовать нельзя.
                        vertexOffset = std::min(vertexOffset + 1, 0);
                        std::cout << "glDrawArrays count offset: " << vertexOffset << '\n';
                        updateTitle();
                        break;

                    case sf::Keyboard::Key::L:
                        wireframe = !wireframe;
                        glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
                        std::cout << "wireframe: " << (wireframe ? "on" : "off") << '\n';
                        updateTitle();
                        break;

                    case sf::Keyboard::Key::R:
                        vertexOffset = 0;
                        updateTitle();
                        std::cout << "glDrawArrays count offset: 0\n";
                        break;

                    case sf::Keyboard::Key::S:
                        saveFrame = true;
                        break;

                    case sf::Keyboard::Key::P:
                        // Эксперимент задания 2: правим константу цвета в
                        // shaders/flat_color.frag и перечитываем шейдеры.
                        for (ShadingMode& mode : modes)
                        {
                            if (buildModeProgram(mode))
                                std::cout << "shaders reloaded: '" << mode.name
                                          << "', program id = " << mode.program.id << '\n';
                            else
                                std::cerr << "shader reload failed for '" << mode.name
                                          << "', previous program is kept\n";
                        }
                        checkGLError("shader reload");
                        break;

                    default:
                        break;
                }
            }
        }

        // Очистка буфера кадра
        glClearColor(0.09f, 0.11f, 0.16f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Отрисовка всех фигур одной программой. В режиме uniform цвет каждой
        // фигуры отправляется отдельным glUniform3f перед её draw-вызовом.
        const ShadingMode& mode = modes[currentMode];
        glUseProgram(mode.program.id);

        for (std::size_t i = 0; i < shapes.size(); ++i)
        {
            const GLsizei count = std::clamp<GLsizei>(
                shapes[i]->vertexCount() + vertexOffset, 0, shapes[i]->vertexCount());
            if (count <= 0)
                continue;

            if (mode.usesColorUniform)
            {
                const Rgb& color = kPalettes[paletteIndex][i % kShapeCount];
                glUniform3f(mode.colorLocation, color.r, color.g, color.b);
            }

            shapes[i]->draw(count, layout);
        }

        glUseProgram(0);
        checkGLError("draw");

        // Сохранение кадра делается до window.display(): буфер кадра ещё
        // содержит то, что только что нарисовано.
        if (saveFrame)
        {
            const sf::Vector2u frameSize = window.getSize();
            if (saveFramebufferToBmp("screenshot.bmp", static_cast<int>(frameSize.x),
                                     static_cast<int>(frameSize.y)))
                std::cout << "saved screenshot.bmp (" << frameSize.x << 'x' << frameSize.y << ")\n";
            else
                std::cerr << "could not save screenshot.bmp\n";
            checkGLError("glReadPixels");
            saveFrame = false;
        }

        window.display();

        ++framesInSecond;
        ++totalFrames;

        const auto now = std::chrono::steady_clock::now();
        if (now - lastFpsTime >= std::chrono::seconds(1))
        {
            const double seconds = std::chrono::duration<double>(now - lastFpsTime).count();
            std::cout << "FPS: " << static_cast<double>(framesInSecond) / seconds << '\n';

            framesInSecond = 0;
            lastFpsTime    = now;
        }
    }

    // --- 7. Освобождение ресурсов, пока контекст ещё активен -----------------
    if (!window.setActive(true))
        std::cerr << "could not activate OpenGL context before cleanup\n";

    for (auto& shape : shapes)
        shape->release();
    checkGLError("shape release");

    for (ShadingMode& mode : modes)
        destroyProgram(mode.program);
    checkGLError("cleanup");

    // Сведение: проверяем, что все GL-объекты действительно удалены.
    const int liveVaos     = liveVertexArrayCount();
    const int liveVbos     = liveBufferCount();
    const int livePrograms = liveProgramCount();
    std::cout << "resources after cleanup: VAO " << liveVaos << ", VBO " << liveVbos
              << ", programs " << livePrograms << '\n';

    window.close();

    if (liveVaos != 0 || liveVbos != 0 || livePrograms != 0)
    {
        std::cerr << "GL resource leak detected\n";
        return 1;
    }

    std::cout << "total frames: " << totalFrames << '\n';
    return 0;
}
