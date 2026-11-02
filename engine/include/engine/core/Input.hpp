#pragma once

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

#include <glm/glm.hpp>

namespace Engine {

    /// @brief Static input manager wrapping SFML keyboard/mouse queries.
    ///
    /// Usage:
    ///   if (Input::IsKeyPressed(sf::Keyboard::Key::W)) { ... }
    ///   glm::vec2 mouse = Input::GetMousePosition(window);
    class Input {
    public:
        Input() = delete;

        /// True while the key is held down.
        static bool IsKeyPressed(sf::Keyboard::Key key);

        /// True while the mouse button is held down.
        static bool IsMouseButtonPressed(sf::Mouse::Button button);

        /// Mouse position relative to the desktop.
        static glm::vec2 GetMousePosition();
    };

} // namespace Engine
