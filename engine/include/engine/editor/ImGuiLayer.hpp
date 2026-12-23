#pragma once

#include <SFML/Window.hpp>

namespace Engine {

    // связующий слой между библиотекой ImGui, окном SFML и рендером OpenGL
    class ImGuiLayer {
    public:
        ImGuiLayer() = delete;

        // создает контекст ImGui, настраивает темную тему и подключает бэкенд OpenGL3
        static void Init(sf::Window& window);
        // освобождает ресурсы ImGui перед выходом из программы
        static void Shutdown();

        // переводит события мыши, колесика, клавиш и текста из SFML в формат ImGui
        static void ProcessEvent(const sf::Event& event);

        // открывает новый кадр интерфейса перед вызовами ImGui::Begin(...)
        static void Begin();

        // собирает геометрию всех окон интерфейса и отрисовывает ее через OpenGL
        static void End();

        // возвращает true, если курсор ввода сейчас стоит в текстовом поле ImGui (чтобы не двигать игрока при наборе текста)
        static bool WantCaptureKeyboard();

        // возвращает true, если мышь сейчас взаимодействует с окнами интерфейса ImGui
        static bool WantCaptureMouse();


        
    private:
        static sf::Window* s_Window; // поле для хранения указателя на окно SFML
    };

} 
