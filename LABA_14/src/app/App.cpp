#include "app/App.h"

#include "core/AssetPath.h"
#include "gfx/Camera.h"
#include "gfx/GLCommon.h"
#include "gfx/Lighting.h"
#include "gfx/ObjLoader.h"
#include "gfx/Shader.h"
#include "gfx/TextRenderer.h"
#include "platform/Window.h"
#include "scene/Scene.h"
#include "scene/SceneBuilder.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace app {
namespace {

constexpr std::size_t kKeyCount = static_cast<std::size_t>(core::Key::Count);

std::array<unsigned char, 4> readPixel(int x, int y) {
    std::array<unsigned char, 4> pixel{};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel.data());
    return pixel;
}

void writePpm(const std::filesystem::path& path, int width, int height,
              const std::vector<unsigned char>& rgb) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("Cannot write screenshot: " + path.string());
    }
    out << "P6\n" << width << ' ' << height << "\n255\n";
    for (int y = height - 1; y >= 0; --y) {
        const auto offset = static_cast<std::size_t>(y) * static_cast<std::size_t>(width) * 3;
        out.write(reinterpret_cast<const char*>(rgb.data() + offset), width * 3);
    }
}

int drainGlErrors() {
    int count = 0;
    while (glGetError() != GL_NO_ERROR) {
        ++count;
    }
    return count;
}

const char* modeName(int mode) {
    switch (mode) {
    case 0: return "освещение";
    case 1: return "нормали";
    case 2: return "UV";
    default: return "?";
    }
}

} // namespace

int App::run() {
    const bool smoke = options_.smokeFrames > 0 || !options_.screenshot.empty();
    const int smokeFrames = options_.smokeFrames > 0
                                ? options_.smokeFrames
                                : (!options_.screenshot.empty() ? 1 : 0);

    core::WindowDesc desc;
    desc.width = options_.width;
    desc.height = options_.height;
    desc.title = "LABA 14 | Lighting";
    desc.vsync = options_.vsync && !smoke;
    // The window stays hidden while the scene and shaders are being built
    // (the large OBJ files can take several seconds in Debug), then App shows
    // it after the first frame has been presented.
    desc.visible = false;
    desc.msaa = smokeFrames == 0 ? options_.msaa : 0;

    core::Window window(desc);
    gfx::initLoader();
    std::printf("%s\n", gfx::glInfoString().c_str());

    gfx::Camera camera;
    camera.setTarget({0.0f, 0.92f, 0.02f});
    camera.setOrbit(26.0f, 20.0f, 2.0f);
    camera.setViewport(desc.width, desc.height);

    const auto loadStart = std::chrono::steady_clock::now();
    gfx::TextureCache textures;
    scene::Scene scene;
    scene::buildScene(scene, textures);
    const double loadSeconds =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - loadStart).count();

    if (scene.objects().empty() || scene.lights().empty()) {
        throw std::runtime_error("Scene has no objects or lights");
    }

    std::size_t selected = 0;
    for (std::size_t i = 0; i < scene.objects().size(); ++i) {
        if (scene.objects()[i].name == "megatron") {
            selected = i;
            break;
        }
    }

    if (options_.hasYaw) {
        for (std::size_t i = 0; i < scene.objects().size(); ++i) {
            scene::Object& object = scene.objects()[i];
            if (object.name == options_.yawObject) {
                object.yawDegrees = options_.yawDegrees;
                selected = i;
                break;
            }
        }
    }

    if (!options_.view.empty() && options_.view != "desk") {
        if (options_.view == "mug") {
            camera.setTarget({0.38f, 0.80f, 0.18f});
            camera.setOrbit(25.0f, 12.0f, 0.45f);
        } else if (options_.view == "laptop") {
            camera.setTarget({-0.25f, 0.88f, 0.02f});
            camera.setOrbit(35.0f, 12.0f, 0.75f);
        } else if (options_.view == "lamp") {
            camera.setTarget({0.58f, 0.95f, -0.08f});
            camera.setOrbit(20.0f, 18.0f, 0.85f);
        } else if (options_.view == "megatron") {
            camera.setTarget({-0.68f, 0.92f, 0.06f});
            camera.setOrbit(5.0f, 5.0f, 0.60f);
        } else {
            std::fprintf(stderr, "Unknown view: %s\n", options_.view.c_str());
        }
    }

    if (!options_.onlyLight.empty()) {
        bool found = false;
        for (gfx::Light& light : scene.lights()) {
            const bool match = light.id == options_.onlyLight;
            light.enabled = match;
            found = found || match;
        }
        if (!found) {
            std::fprintf(stderr, "Unknown light: %s\n", options_.onlyLight.c_str());
        }
    }

    std::printf("SCENE objects=%zu triangles=%zu lights=%zu load=%.2fs\n",
                scene.objects().size(), scene.triangleCount(), scene.lights().size(), loadSeconds);

    gfx::Shader litShader(core::assetPath("shaders/scene.vert"),
                          core::assetPath("shaders/lit.frag"));

    gfx::TextRenderer text(core::assetPath("fonts/hud.png"), core::assetPath("fonts/hud.atlas"),
                           core::assetPath("shaders/text.vert"),
                           core::assetPath("shaders/text.frag"));

    int mode = std::clamp(options_.mode, 0, 2);
    bool culling = true;
    gfx::Lighting lighting;
    if (!options_.onlyLight.empty()) {
        for (std::size_t i = 0; i < scene.lights().size(); ++i) {
            if (scene.lights()[i].id == options_.onlyLight) {
                lighting.select(i, scene.lights().size());
                break;
            }
        }
    }
    std::array<bool, kKeyCount> previousKeys{};

    auto pressed = [&](core::Key key) {
        const auto index = static_cast<std::size_t>(key);
        const bool down = window.isKeyDown(key);
        const bool edge = down && !previousKeys[index];
        previousKeys[index] = down;
        return edge;
    };

    const auto start = std::chrono::steady_clock::now();
    double previousTime = 0.0;
    double fpsAccumulator = 0.0;
    int fpsFrames = 0;
    float fps = 0.0f;
    int totalFrames = 0;
    std::array<unsigned char, 4> centerPixel{};
    std::array<unsigned char, 4> topPixel{};
    bool smokeDone = false;

    while (window.pollEvents()) {
        const auto now = std::chrono::steady_clock::now();
        const double time = std::chrono::duration<double>(now - start).count();
        const double delta = time - previousTime;
        previousTime = time;

        if (window.isKeyDown(core::Key::Escape)) {
            window.requestClose();
        }

        if (window.isMouseDown(0)) {
            const glm::ivec2 movement = window.mouseDelta();
            camera.orbit(static_cast<float>(movement.x) * 0.25f,
                         static_cast<float>(-movement.y) * 0.25f);
        }
        if (const float wheel = window.wheelDelta(); wheel != 0.0f) {
            camera.zoom(std::pow(0.9f, wheel));
        }

        if (pressed(core::Key::Tab)) {
            selected = (selected + 1) % scene.objects().size();
        }
        scene::Object& selectedObject = scene.objects()[selected];

        if (pressed(core::Key::M)) {
            const int next = (static_cast<int>(selectedObject.lighting) + 1) % 3;
            selectedObject.lighting = static_cast<gfx::LightingModel>(next);
        }

        const std::size_t lightTotal = scene.lights().size();
        if (pressed(core::Key::Num1)) {
            lighting.select(0, lightTotal);
        }
        if (pressed(core::Key::Num2)) {
            lighting.select(1, lightTotal);
        }
        if (pressed(core::Key::Num3)) {
            lighting.select(2, lightTotal);
        }
        if (pressed(core::Key::Space)) {
            lighting.toggle(scene.lights());
        }
        if (pressed(core::Key::Cull)) {
            culling = !culling;
        }
        if (pressed(core::Key::V)) {
            mode = (mode + 1) % 3;
        }

        const bool fineRotation = window.isKeyDown(core::Key::LShift) ||
                                  window.isKeyDown(core::Key::RShift);
        const float yawSpeed = fineRotation ? 15.0f : 90.0f;
        if (window.isKeyDown(core::Key::Q)) {
            selectedObject.yawDegrees -= yawSpeed * static_cast<float>(delta);
        }
        if (window.isKeyDown(core::Key::E)) {
            selectedObject.yawDegrees += yawSpeed * static_cast<float>(delta);
        }

        lighting.update(window, scene.lights(), static_cast<float>(delta));

        const glm::ivec2 size = window.framebufferSize();
        camera.setViewport(size.x, size.y);

        glViewport(0, 0, size.x, size.y);
        glClearColor(0.012f, 0.015f, 0.022f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LESS);
        if (culling) {
            glEnable(GL_CULL_FACE);
            glCullFace(GL_BACK);
            glFrontFace(GL_CCW);
        } else {
            glDisable(GL_CULL_FACE);
        }
        glDisable(GL_BLEND);

        const glm::mat4 viewProjection = camera.viewProjection();

        litShader.use();
        lighting.upload(litShader, scene.lights(), camera.position(), mode);

        for (const scene::Object& object : scene.objects()) {
            if (!object.visible || object.model == nullptr) {
                continue;
            }

            const glm::mat4 model = object.transform();
            litShader.setMat4("uViewProj", viewProjection);
            litShader.setMat4("uModel", model);
            litShader.setMat3("uNormalMatrix",
                              glm::transpose(glm::inverse(glm::mat3(model))));
            litShader.setInt("uLightingModel", static_cast<int>(object.lighting));

            for (const gfx::GpuPart& part : object.model->parts) {
                const bool hasTexture = part.material.albedo != nullptr;
                litShader.setInt("uHasAlbedo", hasTexture ? 1 : 0);
                litShader.setVec3("uBaseColor", hasTexture
                                                  ? object.tint
                                                  : part.material.diffuse * object.tint);
                litShader.setVec3("uEmissive", part.material.emissive);
                litShader.setVec3("uSpecularColor", part.material.specular);
                litShader.setFloat("uShininess", std::max(part.material.shininess, 1.0f));
                if (hasTexture) {
                    part.material.albedo->bind(0);
                }
                part.mesh.draw();
            }
        }

        char info[256];
        std::snprintf(info, sizeof(info), "OpenGL 3.3 core  |  %dx%d  |  %.1f FPS  |  режим: %s",
                      size.x, size.y, fps, modeName(mode));

        char objectInfo[256];
        std::snprintf(objectInfo, sizeof(objectInfo), "объект: %s  |  модель: %s  |  yaw %.1f°",
                      selectedObject.name.c_str(),
                      gfx::lightingModelName(selectedObject.lighting), selectedObject.yawDegrees);

        const gfx::Light& light = scene.lights()[lighting.selected()];
        char lightInfo[256];
        std::snprintf(lightInfo, sizeof(lightInfo), "свет %zu/%zu: %s (%s) %s  |  I=%.2f",
                      lighting.selected() + 1, scene.lights().size(), light.name.c_str(),
                      gfx::lightTypeName(light.type), light.enabled ? "вкл" : "выкл",
                      light.intensity);

        char lightDetail[256];
        if (light.type == gfx::LightType::Directional) {
            std::snprintf(lightDetail, sizeof(lightDetail), "направление (%.2f %.2f %.2f)",
                          light.direction.x, light.direction.y, light.direction.z);
        } else if (light.type == gfx::LightType::Point) {
            std::snprintf(lightDetail, sizeof(lightDetail), "позиция (%.2f %.2f %.2f)",
                          light.position.x, light.position.y, light.position.z);
        } else {
            std::snprintf(lightDetail, sizeof(lightDetail),
                          "позиция (%.2f %.2f %.2f)  направление (%.2f %.2f %.2f)  конус %.0f°/%.0f°",
                          light.position.x, light.position.y, light.position.z,
                          light.direction.x, light.direction.y, light.direction.z,
                          std::min(light.innerDegrees, light.outerDegrees), light.outerDegrees);
        }

        const glm::vec4 primary(0.92f, 0.96f, 1.0f, 1.0f);
        const glm::vec4 secondary(0.62f, 0.72f, 0.84f, 1.0f);
        const glm::vec4 accent(0.95f, 0.75f, 0.42f, 1.0f);

        float lineY = 14.0f;
        text.draw(size.x, size.y, 18.0f, lineY, 20.0f, primary,
                  "ЛАБА 14 | источники освещения");
        lineY += text.lineHeight(20.0f) + 4.0f;
        text.draw(size.x, size.y, 18.0f, lineY, 16.0f, secondary, info);
        lineY += text.lineHeight(16.0f);
        text.draw(size.x, size.y, 18.0f, lineY, 16.0f, accent, objectInfo);
        lineY += text.lineHeight(16.0f);
        text.draw(size.x, size.y, 18.0f, lineY, 16.0f, accent, lightInfo);
        lineY += text.lineHeight(16.0f);
        text.draw(size.x, size.y, 18.0f, lineY, 16.0f, secondary, lightDetail);
        lineY += text.lineHeight(16.0f);
        text.draw(size.x, size.y, 18.0f, lineY, 15.0f, secondary,
                  "1/2/3 — свет  Space — вкл/выкл  WASD — позиция  R/F — вверх/вниз");
        lineY += text.lineHeight(15.0f);
        text.draw(size.x, size.y, 18.0f, lineY, 15.0f, secondary,
                  "стрелки — направление  -/= — интенсивность  Z/X — конус  V — режим  Tab/Q/E — объект  M — модель  C — culling");

        const bool lastFrame = smokeFrames > 0 && totalFrames + 1 >= smokeFrames;
        if (lastFrame) {
            centerPixel = readPixel(size.x / 2, size.y / 2);
            topPixel = readPixel(size.x / 2, static_cast<int>(static_cast<float>(size.y) * 0.9f));

            if (!options_.screenshot.empty()) {
                std::vector<unsigned char> rgb(static_cast<std::size_t>(size.x) *
                                               static_cast<std::size_t>(size.y) * 3);
                glPixelStorei(GL_PACK_ALIGNMENT, 1);
                glReadPixels(0, 0, size.x, size.y, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
                writePpm(options_.screenshot, size.x, size.y, rgb);
            }
            smokeDone = true;
        }

        window.swapBuffers();
        ++totalFrames;
        if (!smoke && totalFrames == 1) {
            window.setVisible(true);
        }

        fpsAccumulator += delta;
        ++fpsFrames;
        if (fpsAccumulator > 0.4) {
            fps = static_cast<float>(static_cast<double>(fpsFrames) / fpsAccumulator);
            fpsAccumulator = 0.0;
            fpsFrames = 0;
        }

        if (!smoke && (totalFrames % 15) == 0) {
            char title[160];
            std::snprintf(title, sizeof(title), "LABA 14 | Lighting | %.1f FPS", fps);
            window.setTitle(title);
        }

        if (lastFrame) {
            break;
        }
    }

    const int glErrors = drainGlErrors();
    if (glErrors > 0) {
        std::fprintf(stderr, "GL errors after frame: %d\n", glErrors);
    }

    if (smokeDone) {
        const double elapsed =
            std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
        const double averageFps = elapsed > 0.0 ? static_cast<double>(totalFrames) / elapsed : 0.0;
        std::printf(
            "SMOKE_OK frames=%d fps=%.1f center=(%u,%u,%u) top=(%u,%u,%u) gl_errors=%d\n",
            totalFrames, averageFps, centerPixel[0], centerPixel[1], centerPixel[2], topPixel[0],
            topPixel[1], topPixel[2], glErrors);
        return 0;
    }

    if (smoke) {
        std::fprintf(stderr, "SMOKE_FAIL: the window closed before the test finished\n");
        return 2;
    }

    return 0;
}

} // namespace app
