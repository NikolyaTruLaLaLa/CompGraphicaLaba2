#include "platform/Window.h"

#include <SFML/Window.hpp>

#include <array>
#include <optional>
#include <utility>

namespace core {
namespace {

constexpr std::size_t kKeyCount = static_cast<std::size_t>(Key::Count);

sf::String sfmlString(const std::string& text) {
    return sf::String::fromUtf8(text.begin(), text.end());
}

std::optional<Key> fromSfKey(sf::Keyboard::Key key) {
    switch (key) {
    case sf::Keyboard::Key::Escape: return Key::Escape;
    case sf::Keyboard::Key::Tab: return Key::Tab;
    case sf::Keyboard::Key::Space: return Key::Space;
    case sf::Keyboard::Key::L: return Key::L;
    case sf::Keyboard::Key::H: return Key::H;
    case sf::Keyboard::Key::C: return Key::Cull;
    case sf::Keyboard::Key::M: return Key::M;
    case sf::Keyboard::Key::K: return Key::K;
    case sf::Keyboard::Key::W: return Key::W;
    case sf::Keyboard::Key::A: return Key::A;
    case sf::Keyboard::Key::S: return Key::S;
    case sf::Keyboard::Key::D: return Key::D;
    case sf::Keyboard::Key::R: return Key::R;
    case sf::Keyboard::Key::F: return Key::F;
    case sf::Keyboard::Key::V: return Key::V;
    case sf::Keyboard::Key::Z: return Key::Z;
    case sf::Keyboard::Key::X: return Key::X;
    case sf::Keyboard::Key::Q: return Key::Q;
    case sf::Keyboard::Key::E: return Key::E;
    case sf::Keyboard::Key::Num1: return Key::Num1;
    case sf::Keyboard::Key::Num2: return Key::Num2;
    case sf::Keyboard::Key::Num3: return Key::Num3;
    case sf::Keyboard::Key::Left: return Key::Left;
    case sf::Keyboard::Key::Right: return Key::Right;
    case sf::Keyboard::Key::Up: return Key::Up;
    case sf::Keyboard::Key::Down: return Key::Down;
    case sf::Keyboard::Key::PageUp: return Key::PageUp;
    case sf::Keyboard::Key::PageDown: return Key::PageDown;
    case sf::Keyboard::Key::LShift: return Key::LShift;
    case sf::Keyboard::Key::RShift: return Key::RShift;
    case sf::Keyboard::Key::LBracket: return Key::LBracket;
    case sf::Keyboard::Key::RBracket: return Key::RBracket;
    case sf::Keyboard::Key::Equal: return Key::Equal;
    case sf::Keyboard::Key::Hyphen: return Key::Hyphen;
    case sf::Keyboard::Key::F1: return Key::F1;
    case sf::Keyboard::Key::F2: return Key::F2;
    case sf::Keyboard::Key::F3: return Key::F3;
    case sf::Keyboard::Key::F5: return Key::F5;
    case sf::Keyboard::Key::F12: return Key::F12;
    default: return std::nullopt;
    }
}

int buttonIndex(sf::Mouse::Button button) {
    switch (button) {
    case sf::Mouse::Button::Left: return 0;
    case sf::Mouse::Button::Right: return 1;
    case sf::Mouse::Button::Middle: return 2;
    default: return -1;
    }
}

} // namespace

struct Window::Impl {
    explicit Impl(const WindowDesc& desc)
        : window(sf::VideoMode(sf::Vector2u{static_cast<unsigned>(desc.width),
                                            static_cast<unsigned>(desc.height)}),
                 sfmlString(desc.title),
                 sf::State::Windowed,
                 makeSettings(desc)) {
        window.setVerticalSyncEnabled(desc.vsync);
        window.setVisible(desc.visible);
        (void)window.setActive(true);
        lastMouse = sf::Mouse::getPosition(window);
    }

    static sf::ContextSettings makeSettings(const WindowDesc& desc) {
        sf::ContextSettings settings;
        settings.depthBits = 24;
        settings.stencilBits = 8;
        settings.antiAliasingLevel = static_cast<unsigned>(desc.msaa);
        settings.majorVersion = static_cast<unsigned>(desc.glMajor);
        settings.minorVersion = static_cast<unsigned>(desc.glMinor);
        settings.attributeFlags = sf::ContextSettings::Attribute::Core;
        return settings;
    }

    sf::Window window;
    std::array<bool, kKeyCount> keys{};
    std::array<bool, 3> mouseButtons{};
    bool closeRequested = false;
    sf::Vector2i lastMouse{};
    bool firstMouseMove = true;
};

Window::Window(const WindowDesc& desc)
    : impl_(std::make_unique<Impl>(desc)) {
}

Window::~Window() = default;

Window::Window(Window&&) noexcept = default;

Window& Window::operator=(Window&&) noexcept = default;

bool Window::pollEvents() {
    mouseDelta_ = {0, 0};
    wheelDelta_ = 0.0f;

    while (const std::optional event = impl_->window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            impl_->closeRequested = true;
        } else if (const auto* pressed = event->getIf<sf::Event::KeyPressed>()) {
            if (const auto key = fromSfKey(pressed->code)) {
                impl_->keys[static_cast<std::size_t>(*key)] = true;
            }
        } else if (const auto* released = event->getIf<sf::Event::KeyReleased>()) {
            if (const auto key = fromSfKey(released->code)) {
                impl_->keys[static_cast<std::size_t>(*key)] = false;
            }
        } else if (const auto* moved = event->getIf<sf::Event::MouseMoved>()) {
            mousePosition_ = {moved->position.x, moved->position.y};
            if (!impl_->firstMouseMove) {
                mouseDelta_.x += mousePosition_.x - impl_->lastMouse.x;
                mouseDelta_.y += mousePosition_.y - impl_->lastMouse.y;
            }
            impl_->lastMouse = moved->position;
            impl_->firstMouseMove = false;
        } else if (const auto* button = event->getIf<sf::Event::MouseButtonPressed>()) {
            const int index = buttonIndex(button->button);
            if (index >= 0) {
                impl_->mouseButtons[static_cast<std::size_t>(index)] = true;
            }
        } else if (const auto* mouseReleased = event->getIf<sf::Event::MouseButtonReleased>()) {
            const int index = buttonIndex(mouseReleased->button);
            if (index >= 0) {
                impl_->mouseButtons[static_cast<std::size_t>(index)] = false;
            }
        } else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>()) {
            wheelDelta_ += wheel->delta;
        } else if (event->is<sf::Event::FocusLost>()) {
            impl_->keys.fill(false);
            impl_->mouseButtons.fill(false);
        } else if (event->is<sf::Event::FocusGained>()) {
            impl_->lastMouse = sf::Mouse::getPosition(impl_->window);
            impl_->firstMouseMove = true;
        }
    }

    return !impl_->closeRequested && impl_->window.isOpen();
}

bool Window::isKeyDown(Key key) const {
    const auto index = static_cast<std::size_t>(key);
    return index < kKeyCount && impl_->keys[index];
}

bool Window::isMouseDown(int button) const {
    if (button < 0 || button > 2) {
        return false;
    }
    return impl_->mouseButtons[static_cast<std::size_t>(button)];
}

glm::ivec2 Window::framebufferSize() const {
    const sf::Vector2u size = impl_->window.getSize();
    return {static_cast<int>(size.x), static_cast<int>(size.y)};
}

void Window::setTitle(const std::string& title) {
    impl_->window.setTitle(sfmlString(title));
}

void Window::setVisible(bool visible) {
    impl_->window.setVisible(visible);
}

void Window::swapBuffers() {
    impl_->window.display();
}

void Window::requestClose() {
    impl_->closeRequested = true;
}

bool Window::isOpen() const {
    return impl_->window.isOpen();
}

} // namespace core
