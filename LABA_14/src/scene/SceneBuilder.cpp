#include "scene/SceneBuilder.h"

#include "core/AssetPath.h"
#include "gfx/GpuModel.h"
#include "scene/Scene.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cstdio>
#include <string>

namespace scene {
namespace {

gfx::GpuModel& loadModel(Scene& scene, gfx::TextureCache& textures, const std::string& file) {
    gfx::Model model = gfx::loadObj(core::assetPath("models/" + file), textures);
    std::printf("  loaded %-12s parts=%zu\n", file.c_str(), model.parts.size());
    return scene.addModel(model);
}

} // namespace

void buildScene(Scene& scene, gfx::TextureCache& textures) {
    std::printf("scene:\n");

    gfx::GpuModel& desk = loadModel(scene, textures, "desk.obj");
    gfx::GpuModel& floor = loadModel(scene, textures, "floor.obj");
    gfx::GpuModel& wall = loadModel(scene, textures, "wall.obj");
    gfx::GpuModel& laptop = loadModel(scene, textures, "laptop.obj");
    gfx::GpuModel& mug = loadModel(scene, textures, "mug.obj");
    gfx::GpuModel& notebookA = loadModel(scene, textures, "notebook_a.obj");
    gfx::GpuModel& notebookB = loadModel(scene, textures, "notebook_b.obj");
    gfx::GpuModel& pen = loadModel(scene, textures, "pen.obj");
    gfx::GpuModel& marker = loadModel(scene, textures, "marker.obj");
    gfx::GpuModel& lamp = loadModel(scene, textures, "lamp.obj");
    gfx::GpuModel& megatron = loadModel(scene, textures, "megatron.obj");

    scene.addObject("floor", floor, {0.0f, 0.0f, 0.0f}, 0.0f, 1.0f,
                    gfx::LightingModel::Phong);
    scene.addObject("desk", desk, {0.0f, 0.0f, 0.0f}, 0.0f, 1.0f,
                    gfx::LightingModel::Phong);
    scene.addObject("wall", wall, {0.0f, 0.0f, 0.0f}, 0.0f, 1.0f,
                    gfx::LightingModel::Phong);

    scene.addObject("laptop", laptop, {-0.28f, 0.75f, 0.02f}, 30.0f, 1.0f,
                    gfx::LightingModel::Rim);
    scene.addObject("mug", mug, {0.38f, 0.75f, 0.18f}, 0.0f, 1.0f,
                    gfx::LightingModel::Toon);
    scene.addObject("notebook_a", notebookA, {0.02f, 0.75f, 0.30f}, 8.0f, 1.0f,
                    gfx::LightingModel::Toon);
    scene.addObject("notebook_b", notebookB, {0.30f, 0.75f, -0.28f}, -20.0f, 1.0f,
                    gfx::LightingModel::Toon);
    scene.addObject("pen", pen, {0.02f, 0.762f, 0.31f}, 60.0f, 1.0f,
                    gfx::LightingModel::Rim);
    scene.addObject("marker", marker, {0.32f, 0.758f, 0.02f}, -35.0f, 1.0f,
                    gfx::LightingModel::Rim);
    scene.addObject("lamp", lamp, {0.62f, 0.75f, -0.25f}, -114.0f, 1.0f,
                    gfx::LightingModel::Rim);

    // The imported figurine is 1.0 unit tall with its origin at the centre.
    scene::Object& megatronObject =
        scene.addObject("megatron", megatron, {-0.68f, 0.89f, 0.06f}, 0.0f, 0.28f,
                        gfx::LightingModel::Phong);
    megatronObject.tint = {1.45f, 1.45f, 1.50f};

    auto findObject = [&](const char* name) -> scene::Object* {
        for (scene::Object& object : scene.objects()) {
            if (object.name == name) {
                return &object;
            }
        }
        return nullptr;
    };

    const scene::Object* laptopObject = findObject("laptop");
    const scene::Object* lampObject = findObject("lamp");
    if (laptopObject == nullptr || lampObject == nullptr) {
        return;
    }

    // Point light inside the laptop screen: transform its local centre.
    const glm::mat4 tilt =
        glm::rotate(glm::mat4(1.0f), glm::radians(-15.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    const glm::vec3 hinge(0.0f, 0.022f, -0.12f);
    const glm::vec3 screenLocal =
        hinge + glm::vec3(tilt * glm::vec4(glm::vec3(0.0f, 0.11f, 0.007f) - hinge, 1.0f));
    const glm::mat4 laptopTransform = laptopObject->transform();
    const glm::vec3 screenPosition =
        glm::vec3(laptopTransform * glm::vec4(screenLocal, 1.0f));
    const glm::vec3 screenNormal = glm::normalize(
        glm::mat3(laptopTransform) * glm::mat3(tilt) * glm::vec3(0.0f, 0.0f, 1.0f));

    // Spot light at the lamp shade opening, aimed along the shade axis.
    const glm::vec3 lampTop(0.10f, 0.35f, -0.12f);
    const glm::vec3 lampAxis = glm::normalize(glm::vec3(0.35f, -1.0f, 0.15f));
    const glm::vec3 shadeLocal = lampTop + lampAxis * 0.08f;
    const glm::mat4 lampTransform = lampObject->transform();
    const glm::vec3 shadePosition = glm::vec3(lampTransform * glm::vec4(shadeLocal, 1.0f));
    const glm::vec3 shadeDirection = glm::normalize(glm::mat3(lampTransform) * lampAxis);

    gfx::Light moon;
    moon.id = "moon";
    moon.name = "Луна";
    moon.type = gfx::LightType::Directional;
    moon.direction = gfx::normalized(glm::vec3(0.35f, -0.55f, 0.75f));
    moon.color = {0.55f, 0.65f, 1.00f};
    moon.intensity = 0.90f;
    scene.addLight(moon);

    gfx::Light screen;
    screen.id = "screen";
    screen.name = "Экран ноутбука";
    screen.type = gfx::LightType::Point;
    // A point in front of the panel approximates the area glow of the screen
    // and also reaches the figurine standing left of the laptop.
    screen.position = screenPosition + screenNormal * 0.22f;
    screen.color = {0.55f, 0.72f, 1.00f};
    screen.intensity = 1.1f;
    screen.kc = 1.0f;
    screen.kl = 0.45f;
    screen.kq = 0.35f;
    scene.addLight(screen);

    gfx::Light lampLight;
    lampLight.id = "lamp";
    lampLight.name = "Лампа";
    lampLight.type = gfx::LightType::Spot;
    lampLight.position = shadePosition;
    lampLight.direction = shadeDirection;
    lampLight.color = {1.00f, 0.72f, 0.38f};
    lampLight.intensity = 2.4f;
    lampLight.kc = 1.0f;
    lampLight.kl = 0.25f;
    lampLight.kq = 0.20f;
    lampLight.innerDegrees = 18.0f;
    lampLight.outerDegrees = 30.0f;
    scene.addLight(lampLight);

    std::printf("  lights: moon(d) screen(p) lamp(s) at (%.2f %.2f %.2f)\n", shadePosition.x,
                shadePosition.y, shadePosition.z);
}

} // namespace scene
