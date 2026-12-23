#pragma once

#include "app/Options.h"

namespace app {

class App {
public:
    explicit App(Options options) : options_(options) {}

    int run();

private:
    Options options_;
};

} // namespace app
