#pragma once

#include "gfx/ObjLoader.h"

namespace scene {

class Scene;

// Loads the generated OBJ files and places the desk composition.
void buildScene(Scene& scene, gfx::TextureCache& textures);

} // namespace scene
