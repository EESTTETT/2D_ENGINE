#pragma once

#include <string>
#include <memory>
#include <optional>

#include <SFML/Window.hpp>

namespace Engine {



    // настройки окна при запуске (заголовок и размеры в пикселях)
    struct WindowProps {
        std::string  Title;
        unsigned int Width;
        unsigned int Height;

        WindowProps(const std::string& title  = "My2DEngine",
                    unsigned int width  = 1280,
                    unsigned int height = 720)
            : Title(title), Width(width), Height(height) {}
    };



    // обертка над окном SFML с инициализацией контекста OpenGL Core и GLAD
    class Window {
    public:
        // создает и открывает окно с нужными параметрами
        explicit Window(const WindowProps& props = WindowProps());

        // запрещаем копировать окно, но разрешаем перемещать его в памяти
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
        Window(Window&&) noexcept = default;
        Window& operator=(Window&&) noexcept = default;

        ~Window();

        // выводит нарисованный кадр на экран (вызывается в конце каждого витка цикла)
        void OnUpdate();

        // проверяет, не закрыл ли пользователь окно
        bool IsOpen() const;

        // принудительно закрывает окно
        void Close();

        // забирает очередное событие из очереди ОС (в SFML возвращает std::optional)
        std::optional<sf::Event> PollEvents();

        // геттеры размеров и ссылки на нативное окно SFML
        unsigned int GetWidth()  const { return m_Data.Width;  }
        unsigned int GetHeight() const { return m_Data.Height; }
        sf::Window&  GetNativeWindow() const { return *m_Window; }

    private:
        struct WindowData {
            std::string  Title;
            unsigned int Width  = 0;
            unsigned int Height = 0;
        };

        // умный указатель автоматически удалит sf::Window при уничтожении класса Window
        std::unique_ptr<sf::Window> m_Window;
        WindowData                  m_Data;
    };

}
