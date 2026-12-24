cmake_minimum_required(VERSION 3.25)

project(laba14 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# Windows headers must not define min/max macros; sources are UTF-8 (Russian HUD).
add_compile_definitions(NOMINMAX WIN32_LEAN_AND_MEAN)
if(MSVC)
    add_compile_options(
        $<$<COMPILE_LANGUAGE:CXX>:/utf-8>
        $<$<COMPILE_LANGUAGE:CXX>:/permissive->
        $<$<COMPILE_LANGUAGE:CXX>:/W4>
    )
endif()

# ---- Vendored dependencies (third_party, no network at build time) ---------
set(SFML_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/sfml/lib/cmake/SFML")
find_package(SFML 3 COMPONENTS System Window CONFIG REQUIRED)
find_package(OpenGL REQUIRED)

# GLEW 2.3.1 - compiled from source as a static library.
add_library(glew STATIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glew/src/glew.c")
target_include_directories(glew PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glew/include")
target_compile_definitions(glew PUBLIC GLEW_STATIC)
target_link_libraries(glew PUBLIC OpenGL::GL)
set_target_properties(glew PROPERTIES C_STANDARD 11)
if(MSVC)
    target_compile_options(glew PRIVATE /W0)
endif()

# GLM is header-only.
add_library(glm_headers INTERFACE)
target_include_directories(glm_headers INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/glm")

# stb_image is header-only.
add_library(stb_headers INTERFACE)
target_include_directories(stb_headers INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/third_party/stb")

# ---- Layers: app -> gfx -> platform -> core ---------------------------------
add_library(lab_core STATIC
    src/core/AssetPath.cpp
)
target_include_directories(lab_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")
target_link_libraries(lab_core PUBLIC glm_headers)

add_library(lab_platform STATIC
    src/platform/Window.cpp
)
target_link_libraries(lab_platform PUBLIC
    lab_core
    SFML::System
    SFML::Window
)

add_library(lab_gfx STATIC
    src/gfx/GLCommon.cpp
    src/gfx/Shader.cpp
    src/gfx/Image.cpp
    src/gfx/Texture.cpp
    src/gfx/Mesh.cpp
    src/gfx/Camera.cpp
    src/gfx/Primitives.cpp
    src/gfx/TextRenderer.cpp
    src/gfx/ObjLoader.cpp
    src/gfx/GpuModel.cpp
    src/gfx/Lighting.cpp
)
target_link_libraries(lab_gfx PUBLIC
    lab_core
    lab_platform
    OpenGL::GL
    glew
    stb_headers
)

add_library(lab_scene STATIC
    src/scene/Scene.cpp
    src/scene/SceneBuilder.cpp
)
target_link_libraries(lab_scene PUBLIC lab_gfx)

add_executable(laba14
    src/app/main.cpp
    src/app/App.cpp
    src/app/Options.cpp
)
target_link_libraries(laba14 PRIVATE
    lab_core
    lab_platform
    lab_gfx
    lab_scene
)

# ---- Runtime layout: assets and DLLs live next to the executable -----------
# Copy only the subdirectories the application really uses, so the 28 MB
# imported model is not duplicated into the build tree while it is staged.
foreach(asset_subdir shaders textures fonts models)
    add_custom_command(TARGET laba14 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/assets/${asset_subdir}"
                "$<TARGET_FILE_DIR:laba14>/assets/${asset_subdir}"
        COMMENT "Copying assets/${asset_subdir}"
    )
endforeach()

# Only the release SFML DLLs are needed; the debug ones add ~20 MB.
foreach(sfml_dll sfml-system-3.dll sfml-window-3.dll)
    add_custom_command(TARGET laba14 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/third_party/sfml/bin/${sfml_dll}"
                "$<TARGET_FILE_DIR:laba14>"
        COMMENT "Copying ${sfml_dll}"
    )
endforeach()

set_target_properties(laba14 PROPERTIES
    VS_DEBUGGER_COMMAND "$<TARGET_FILE:laba14>"
    VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:laba14>"
)

set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT laba14)
