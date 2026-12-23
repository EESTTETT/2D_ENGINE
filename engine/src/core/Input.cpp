#include "engine/core/Input.hpp"
#include <unordered_map>

namespace Engine {

    // таблицы текущего состояния: зажата ли клавиша клавиатуры или кнопка мыши в данный момент
    static std::unordered_map<sf::Keyboard::Key, bool> s_KeyStates;
    static std::unordered_map<sf::Mouse::Button, bool> s_MouseStates;

    // переводит физический скан-код кнопки в стандартный код клавиши SFML
    // благодаря этому управление WASD работает одинаково на английской и русской раскладке
    static sf::Keyboard::Key ScancodeToKey(sf::Keyboard::Scan scan) {
        using S = sf::Keyboard::Scan;
        using K = sf::Keyboard::Key;
        switch (scan) {
            case S::A: return K::A;
            case S::B: return K::B;
            case S::C: return K::C;
            case S::D: return K::D;
            case S::E: return K::E;
            case S::F: return K::F;
            case S::G: return K::G;
            case S::H: return K::H;
            case S::I: return K::I;
            case S::J: return K::J;
            case S::K: return K::K;
            case S::L: return K::L;
            case S::M: return K::M;
            case S::N: return K::N;
            case S::O: return K::O;
            case S::P: return K::P;
            case S::Q: return K::Q;
            case S::R: return K::R;
            case S::S: return K::S;
            case S::T: return K::T;
            case S::U: return K::U;
            case S::V: return K::V;
            case S::W: return K::W;
            case S::X: return K::X;
            case S::Y: return K::Y;
            case S::Z: return K::Z;
            case S::Space:  return K::Space;
            case S::Escape: return K::Escape;
            case S::Left:   return K::Left;
            case S::Right:  return K::Right;
            case S::Up:     return K::Up;
            case S::Down:   return K::Down;
            default:        return K::Unknown;
        }
    }



    
    // разбирает событие окна SFML 3 (методы event.is<T> и event.getIf<T> проверяют тип события внутри sf::Event)
    void Input::ProcessEvent(const sf::Event& event) {
        // если свернули окно или переключились в другую программу, сбрасываем зажатые кнопки, чтобы персонаж не бежал сам
        if (event.is<sf::Event::FocusLost>()) {
            s_KeyStates.clear();
            s_MouseStates.clear();
            return;
        }
        // нажатие клавиши: отмечаем и логический код, и физическую клавишу по скан-коду
        if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
            if (kp->code != sf::Keyboard::Key::Unknown) {
                s_KeyStates[kp->code] = true;
            }
            sf::Keyboard::Key physicalKey = ScancodeToKey(kp->scancode);
            if (physicalKey != sf::Keyboard::Key::Unknown) {
                s_KeyStates[physicalKey] = true;
            }
        }
        // отпускание клавиши
        if (const auto* kr = event.getIf<sf::Event::KeyReleased>()) {
            if (kr->code != sf::Keyboard::Key::Unknown) {
                s_KeyStates[kr->code] = false;
            }
            sf::Keyboard::Key physicalKey = ScancodeToKey(kr->scancode);
            if (physicalKey != sf::Keyboard::Key::Unknown) {
                s_KeyStates[physicalKey] = false;
            }
        }
        // нажатие и отпускание кнопок мыши
        if (const auto* mbp = event.getIf<sf::Event::MouseButtonPressed>()) {
            s_MouseStates[mbp->button] = true;
        }
        if (const auto* mbr = event.getIf<sf::Event::MouseButtonReleased>()) {
            s_MouseStates[mbr->button] = false;
        }
    }



    // проверяет в таблице, удерживается ли сейчас нужная клавиша
    bool Input::IsKeyPressed(sf::Keyboard::Key key) {
        auto it = s_KeyStates.find(key);
        if (it != s_KeyStates.end()) {
            return it->second;
        }
        return false;
    }



    // проверяет в таблице, удерживается ли сейчас кнопка мыши
    bool Input::IsMouseButtonPressed(sf::Mouse::Button button) {
        auto it = s_MouseStates.find(button);
        if (it != s_MouseStates.end()) {
            return it->second;
        }
        return false;
    }



    // запрашивает глобальные координаты курсора мыши через SFML
    glm::vec2 Input::GetMousePosition() {
        auto pos = sf::Mouse::getPosition();
        return { static_cast<float>(pos.x), static_cast<float>(pos.y) };
    }

} 
