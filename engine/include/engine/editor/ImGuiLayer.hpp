#pragma once

#include <SFML/Window.hpp>

namespace Engine {

    /// @brief Инициализирует Dear ImGui с окном SFML 3 и бэкендом OpenGL 3.3.
    ///
    /// Вызовите Init() один раз при старте, ProcessEvent() для каждого события SFML,
    /// Begin()/End() вокруг отрисовки интерфейса ImGui и Shutdown() при выходе.
    class ImGuiLayer {
    public:
        ImGuiLayer() = delete;

        static void Init(sf::Window& window);
        static void Shutdown();

        /// Передать событие SFML в ImGui (клавиатура, мышь и т. д.).
        static void ProcessEvent(const sf::Event& event);

        /// Начать новый кадр ImGui.
        static void Begin();

        /// Отрисовать собранные данные ImGui.
        static void End();

        /// Возвращает true, если ImGui перехватывает ввод клавиатуры (например, фокус в текстовом поле).
        static bool WantCaptureKeyboard();

        /// Возвращает true, если ImGui перехватывает ввод мыши (например, курсор над окном ImGui).
        static bool WantCaptureMouse();

    private:
        static sf::Window* s_Window;
    };

} // namespace Engine
