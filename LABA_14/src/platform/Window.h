#pragma once

#include <array>
#include <memory>
#include <string>

#include <glm/vec2.hpp>

namespace core {

// Keys the application reacts to. Keeping the list explicit (instead of leaking
// sf::Keyboard everywhere) keeps SFML confined to Window.cpp.
enum class Key : int {
    Escape = 0,
    Tab,
    Space,
    L,
    H,
    Cull,
    M,
    K,
    W,
    A,
    S,
    D,
    R,
    F,
    V,
    Z,
    X,
    Q,
    E,
    Num1,
    Num2,
    Num3,
    Left,
    Right,
    Up,
    Down,
    PageUp,
    PageDown,
    LShift,
    RShift,
    LBracket,
    RBracket,
    Equal,
    Hyphen,
    F1,
    F2,
    F3,
    F5,
    F12,
    Count
};

struct WindowDesc {
    int width = 1600;
    int height = 900;
    std::string title = "LABA 14 | Lighting";
    bool vsync = true;
    bool visible = true;
    int glMajor = 3;
    int glMinor = 3;
    int msaa = 4;
};

// Thin SFML window/context wrapper. Exposes keys and mouse deltas as plain data.
class Window {
public:
    explicit Window(const WindowDesc& desc);
    ~Window();

    Window(Window&&) noexcept;
    Window& operator=(Window&&) noexcept;
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    // Processes pending events. Returns false once the window should close.
    // Mouse delta and wheel are accumulated for the current frame.
    bool pollEvents();
    bool isKeyDown(Key key) const;

    // 0 = left, 1 = right, 2 = middle.
    bool isMouseDown(int button) const;
    glm::ivec2 mousePosition() const { return mousePosition_; }
    glm::ivec2 mouseDelta() const { return mouseDelta_; }
    float wheelDelta() const { return wheelDelta_; }

    glm::ivec2 framebufferSize() const;
    void setTitle(const std::string& title);
    void setVisible(bool visible);
    void swapBuffers();
    void requestClose();
    bool isOpen() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;

    glm::ivec2 mousePosition_{0, 0};
    glm::ivec2 mouseDelta_{0, 0};
    float wheelDelta_ = 0.0f;
};

} // namespace core
