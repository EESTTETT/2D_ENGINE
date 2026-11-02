#include "engine/core/Input.hpp"

namespace Engine {

    bool Input::IsKeyPressed(sf::Keyboard::Key key) {
        return sf::Keyboard::isKeyPressed(key);
    }

    bool Input::IsMouseButtonPressed(sf::Mouse::Button button) {
        return sf::Mouse::isButtonPressed(button);
    }

    glm::vec2 Input::GetMousePosition() {
        auto pos = sf::Mouse::getPosition();
        return { static_cast<float>(pos.x), static_cast<float>(pos.y) };
    }

} // namespace Engine
