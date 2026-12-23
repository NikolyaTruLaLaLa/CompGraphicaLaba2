#include "app/App.h"
#include "app/Options.h"

#include <cstdio>
#include <exception>

int main(int argc, char** argv) {
    try {
        app::Options options = app::parseOptions(argc, argv);
        if (options.help) {
            app::printUsage(argv[0]);
            return 0;
        }

        app::App application(options);
        return application.run();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "FATAL: %s\n", error.what());
        return 1;
    }
}
