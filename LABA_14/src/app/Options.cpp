#include "app/Options.h"

#include <cstdio>
#include <cstdlib>
#include <string_view>

namespace app {
namespace {

bool matches(std::string_view argument, std::string_view name) {
    return argument == name;
}

} // namespace

Options parseOptions(int argc, char** argv) {
    Options options;

    for (int i = 1; i < argc; ++i) {
        const std::string_view argument(argv[i]);

        auto nextValue = [&](const char* what) -> std::string {
            if (i + 1 >= argc) {
                std::fprintf(stderr, "Option %s expects a value\n", what);
                std::exit(2);
            }
            return argv[++i];
        };

        if (matches(argument, "--width")) {
            options.width = std::stoi(nextValue("--width"));
        } else if (matches(argument, "--height")) {
            options.height = std::stoi(nextValue("--height"));
        } else if (matches(argument, "--msaa")) {
            options.msaa = std::stoi(nextValue("--msaa"));
        } else if (matches(argument, "--smoke")) {
            options.smokeFrames = std::stoi(nextValue("--smoke"));
        } else if (matches(argument, "--screenshot")) {
            options.screenshot = nextValue("--screenshot");
        } else if (matches(argument, "--yaw")) {
            options.yawObject = nextValue("--yaw");
            options.yawDegrees = std::stof(nextValue("--yaw-degrees"));
            options.hasYaw = true;
        } else if (matches(argument, "--mode")) {
            options.mode = std::stoi(nextValue("--mode"));
        } else if (matches(argument, "--object-model")) {
            options.objectModelObject = nextValue("--object-model");
            options.objectModel = nextValue("--object-model-name");
            options.hasObjectModel = true;
        } else if (matches(argument, "--view")) {
            options.view = nextValue("--view");
        } else if (matches(argument, "--only-light")) {
            options.onlyLight = nextValue("--only-light");
        } else if (matches(argument, "--no-vsync")) {
            options.vsync = false;
        } else if (matches(argument, "--help") || matches(argument, "-h")) {
            options.help = true;
        } else {
            std::fprintf(stderr, "Unknown option: %s\n", argv[i]);
            options.help = true;
        }
    }

    return options;
}

void printUsage(const char* executable) {
    std::printf(
        "Usage: %s [options]\n"
        "  --width N            window width (default 1600)\n"
        "  --height N           window height (default 900)\n"
        "  --msaa N             MSAA sample count (default 4)\n"
        "  --smoke N            render N frames hidden, print SMOKE_OK, exit\n"
        "  --screenshot PATH    write the last frame as a PPM file\n"
        "  --yaw NAME DEGREES   set the yaw of a named object at startup\n"
        "  --mode N             0 lit, 1 normals, 2 UV (for screenshots)\n"
        "  --object-model NAME MODEL   phong | toon | rim for a named object\n"
        "  --view NAME          desk | mug | laptop | lamp | megatron\n"
        "  --only-light NAME    moon | screen | lamp\n"
        "  --no-vsync           disable vertical sync\n"
        "  --help               this text\n",
        executable);
}

} // namespace app
