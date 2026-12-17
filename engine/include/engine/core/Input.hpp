#pragma once

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/Event.hpp>

#include <glm/glm.hpp>

namespace Engine {

    /// @brief Static input manager wrapping window events with fallback.
    ///
    /// Event-driven to avoid macOS IOKit/HID hardware polling issues.
    /// Usage:
    ///   if (Input::IsKeyPressed(sf::Keyboard::Key::A)) { ... }
    ///   glm::vec2 mouse = Input::GetMousePosition();
    class Input {
    public:
        Input() = delete;

        /// Updates internal key and mouse states from window events.
        static void ProcessEvent(const sf::Event& event);

        /// True while the key is held down.
        static bool IsKeyPressed(sf::Keyboard::Key key);

        /// True while the mouse button is held down.
        static bool IsMouseButtonPressed(sf::Mouse::Button button);

        /// Mouse position relative to the desktop.
        static glm::vec2 GetMousePosition();
    };

} // namespace Engine
