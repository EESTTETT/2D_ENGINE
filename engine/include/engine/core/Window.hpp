#pragma once

#include <string>
#include <memory>
#include <optional>

#include <SFML/Window.hpp>

namespace Engine {

    /// @brief Стартовые параметры окна приложения.
    struct WindowProps {
        std::string  Title;
        unsigned int Width;
        unsigned int Height;

        WindowProps(const std::string& title  = "My2DEngine",
                    unsigned int       width  = 1280,
                    unsigned int       height = 720)
            : Title(title), Width(width), Height(height) {}
    };

    /// @brief RAII-обёртка над sf::Window с контекстом OpenGL 3.3 Core.
    ///
    /// Создаёт окно, настраивает параметры контекста OpenGL и загружает
    /// функции GL через GLAD. Поверхность рендеринга — чистый OpenGL
    /// (без зависимости от sfml-graphics).
    class Window {
    public:
        /// Создать и сразу открыть окно.
        explicit Window(const WindowProps& props = WindowProps());

        /// Некопируемый, но перемещаемый объект.
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
        Window(Window&&) noexcept = default;
        Window& operator=(Window&&) noexcept = default;

        ~Window();

        /// Поменять буферы кадра (вызывать в конце каждого кадра).
        void OnUpdate();

        /// Открыто ли ещё окно?
        bool IsOpen() const;

        /// Закрыть окно.
        void Close();

        /// Получить очередное событие SFML (в SFML 3 возвращается std::optional).
        std::optional<sf::Event> PollEvents();

        /// @name Геттеры
        /// @{
        unsigned int GetWidth()  const { return m_Data.Width;  }
        unsigned int GetHeight() const { return m_Data.Height; }
        sf::Window&  GetNativeWindow() const { return *m_Window; }
        /// @}

    private:
        struct WindowData {
            std::string  Title;
            unsigned int Width  = 0;
            unsigned int Height = 0;
        };

        std::unique_ptr<sf::Window> m_Window;
        WindowData                  m_Data;
    };

} // namespace Engine
