#pragma once

#include <SFML/Window.hpp>

namespace Engine {

    /// @brief Initialises Dear ImGui with an SFML 3 window + OpenGL 3.3 backend.
    ///
    /// Call Init() once at startup, ProcessEvent() for each SFML event,
    /// Begin()/End() around your ImGui drawing code, and Shutdown() at exit.
    class ImGuiLayer {
    public:
        ImGuiLayer() = delete;

        static void Init(sf::Window& window);
        static void Shutdown();

        /// Forward an SFML event to ImGui (keyboard, mouse, etc.).
        static void ProcessEvent(const sf::Event& event);

        /// Start a new ImGui frame.
        static void Begin();

        /// Render ImGui draw data.
        static void End();

        /// True if ImGui wants to capture keyboard input (e.g. text field focused).
        static bool WantCaptureKeyboard();

        /// True if ImGui wants to capture mouse input (e.g. hovering over ImGui window).
        static bool WantCaptureMouse();

    private:
        static sf::Window* s_Window;
    };

} // namespace Engine
