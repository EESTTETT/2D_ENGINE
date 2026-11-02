#pragma once

#include <string>
#include <memory>
#include <optional>

#include <SFML/Window.hpp>

namespace Engine {

    /// @brief Startup properties for the application window.
    struct WindowProps {
        std::string  Title;
        unsigned int Width;
        unsigned int Height;

        WindowProps(const std::string& title  = "My2DEngine",
                    unsigned int       width  = 1280,
                    unsigned int       height = 720)
            : Title(title), Width(width), Height(height) {}
    };

    /// @brief RAII wrapper around sf::Window with OpenGL 3.3 Core context.
    ///
    /// Creates the window, sets up OpenGL context settings, and loads
    /// GL functions via GLAD.  The rendering surface is a plain OpenGL
    /// framebuffer — no sfml-graphics dependency.
    class Window {
    public:
        /// Construct and open the window immediately.
        explicit Window(const WindowProps& props = WindowProps());

        /// Non-copyable, movable.
        Window(const Window&) = delete;
        Window& operator=(const Window&) = delete;
        Window(Window&&) noexcept = default;
        Window& operator=(Window&&) noexcept = default;

        ~Window();

        /// Swap buffers (call at the end of each frame).
        void OnUpdate();

        /// Is the window still open?
        bool IsOpen() const;

        /// Close the window.
        void Close();

        /// Poll a single SFML event (SFML 3: returns std::optional).
        std::optional<sf::Event> PollEvents();

        /// @name Accessors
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
