#pragma once

#include <filesystem>
#include <string>

namespace app {

struct Options {
    int width = 1600;
    int height = 900;
    int msaa = 4;
    bool vsync = true;

    // > 0 renders that many frames with a hidden window, then exits.
    int smokeFrames = 0;
    std::filesystem::path screenshot;

    // Optional startup yaw for one named scene object (useful for the
    // imported figurine whose facing direction is not known in advance).
    bool hasYaw = false;
    std::string yawObject;
    float yawDegrees = 0.0f;

    int mode = 0; // 0 lit, 1 normals, 2 UV

    bool hasObjectModel = false;
    std::string objectModelObject;
    std::string objectModel;

    std::string view;      // desk | mug | laptop | lamp | megatron
    std::string onlyLight; // moon | screen | lamp

    bool help = false;
};

Options parseOptions(int argc, char** argv);
void printUsage(const char* executable);

} // namespace app
