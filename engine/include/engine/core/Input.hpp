#pragma once

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/Event.hpp>

#include <glm/glm.hpp>

namespace Engine {

    /// @brief Статический менеджер ввода, обрабатывающий события окна.
    ///
    /// Событийная модель для обхода проблем аппаратного опроса IOKit/HID на macOS.
    /// Использование:
    ///   if (Input::IsKeyPressed(sf::Keyboard::Key::A)) { ... }
    ///   glm::vec2 mouse = Input::GetMousePosition();
    class Input {
    public:
        Input() = delete;

        /// Обновляет внутреннее состояние клавиш и кнопок мыши по событиям окна.
        static void ProcessEvent(const sf::Event& event);

        /// Возвращает true, пока клавиша удерживается нажатой.
        static bool IsKeyPressed(sf::Keyboard::Key key);

        /// Возвращает true, пока кнопка мыши удерживается нажатой.
        static bool IsMouseButtonPressed(sf::Mouse::Button button);

        /// Позиция курсора мыши относительно рабочего стола.
        static glm::vec2 GetMousePosition();
    };

} // namespace Engine
