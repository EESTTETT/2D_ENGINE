#pragma once

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/Event.hpp>

#include <glm/glm.hpp>

namespace Engine {

    // статический класс для проверки нажатий клавиш и мыши
    class Input {
    public:
        Input() = delete;

        // принимает событие SFML и обновляет сдоварь-таблицу зажатых клавиш и кнопок мыши
        static void ProcessEvent(const sf::Event& event);

        // true, пока указанная клавиша зажата
        static bool IsKeyPressed(sf::Keyboard::Key key);

        // true, пока указанная кнопка мыши зажата
        static bool IsMouseButtonPressed(sf::Mouse::Button button);

        // возвр координаты курсора мыши на экране
        static glm::vec2 GetMousePosition();
    };

} 
