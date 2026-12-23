#include "gfx/GLCommon.h"

#include <sstream>
#include <stdexcept>
#include <string>

namespace gfx {
namespace {

std::string glString(GLenum name) {
    const GLubyte* value = glGetString(name);
    return value != nullptr ? reinterpret_cast<const char*>(value) : std::string("<unknown>");
}

} // namespace

void initLoader() {
    glewExperimental = GL_TRUE;
    const GLenum status = glewInit();
    if (status != GLEW_OK) {
        throw std::runtime_error(std::string("GLEW initialization failed: ") +
                                 reinterpret_cast<const char*>(glewGetErrorString(status)));
    }

    // GLEW probes a few legacy enums on a core profile and may leave
    // GL_INVALID_ENUM behind. Clear it so the first real check is meaningful.
    while (glGetError() != GL_NO_ERROR) {
    }
}

std::string glInfoString() {
    std::ostringstream out;
    out << "GL_VERSION  = " << glString(GL_VERSION) << '\n'
        << "GL_RENDERER = " << glString(GL_RENDERER) << '\n'
        << "GL_VENDOR   = " << glString(GL_VENDOR) << '\n'
        << "GLSL        = " << glString(GL_SHADING_LANGUAGE_VERSION);
    return out.str();
}

} // namespace gfx
