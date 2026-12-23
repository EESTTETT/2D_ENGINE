#include "engine/editor/ImGuiLayer.hpp"
#include "engine/core/Logger.hpp"

#include <imgui.h>
#include <imgui_impl_opengl3.h>

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

namespace Engine {

    sf::Window* ImGuiLayer::s_Window = nullptr;

    // сопоставляет клавиши SFML 3 с внутренними кодами ImGuiKey для навигации и горячих клавиш в полях ввода
    static ImGuiKey SFMLKeyToImGui(sf::Keyboard::Key key) {
        using K = sf::Keyboard::Key;
        switch (key) {
            case K::Tab:       return ImGuiKey_Tab;
            case K::Left:      return ImGuiKey_LeftArrow;
            case K::Right:     return ImGuiKey_RightArrow;
            case K::Up:        return ImGuiKey_UpArrow;
            case K::Down:      return ImGuiKey_DownArrow;
            case K::PageUp:    return ImGuiKey_PageUp;
            case K::PageDown:  return ImGuiKey_PageDown;
            case K::Home:      return ImGuiKey_Home;
            case K::End:       return ImGuiKey_End;
            case K::Insert:    return ImGuiKey_Insert;
            case K::Delete:    return ImGuiKey_Delete;
            case K::Backspace: return ImGuiKey_Backspace;
            case K::Space:     return ImGuiKey_Space;
            case K::Enter:     return ImGuiKey_Enter;
            case K::Escape:    return ImGuiKey_Escape;
            case K::A:         return ImGuiKey_A;
            case K::C:         return ImGuiKey_C;
            case K::F:         return ImGuiKey_F;
            case K::V:         return ImGuiKey_V;
            case K::X:         return ImGuiKey_X;
            case K::Y:         return ImGuiKey_Y;
            case K::Z:         return ImGuiKey_Z;
            case K::LAlt:      return ImGuiKey_LeftAlt;
            case K::RAlt:      return ImGuiKey_RightAlt;
            default:           return ImGuiKey_None;
        }
    }

    void ImGuiLayer::Init(sf::Window& window) {
        s_Window = &window;

        // проверяем совпадение версии заголовков ImGui и создаем глобальный контекст интерфейса
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        // отключаем создание файла imgui.ini, так как панели редактора имеют фиксированную раскладку
        io.IniFilename = nullptr;

        // передаем начальные размеры окна в ImGui
        auto size = window.getSize();
        io.DisplaySize = ImVec2(static_cast<float>(size.x), static_cast<float>(size.y));

        // настраиваем скругления, отступы и цветовую палитру темной темы редактора
        ImGui::StyleColorsDark();
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding    = 6.0f;
        style.ChildRounding     = 4.0f;
        style.FrameRounding     = 4.0f;
        style.PopupRounding     = 5.0f;
        style.ScrollbarRounding = 6.0f;
        style.GrabRounding      = 3.0f;
        style.WindowBorderSize  = 1.0f;
        style.FrameBorderSize   = 0.0f;
        style.WindowPadding     = ImVec2(10.0f, 8.0f);
        style.FramePadding      = ImVec2(6.0f, 4.0f);
        style.ItemSpacing       = ImVec2(8.0f, 6.0f);

        ImVec4* c = style.Colors;
        c[ImGuiCol_WindowBg]           = ImVec4(0.11f, 0.12f, 0.15f, 1.00f);
        c[ImGuiCol_ChildBg]            = ImVec4(0.09f, 0.10f, 0.12f, 1.00f);
        c[ImGuiCol_PopupBg]            = ImVec4(0.13f, 0.14f, 0.18f, 0.98f);
        c[ImGuiCol_Border]             = ImVec4(0.22f, 0.24f, 0.30f, 0.85f);
        c[ImGuiCol_TitleBg]            = ImVec4(0.08f, 0.09f, 0.12f, 1.00f);
        c[ImGuiCol_TitleBgActive]      = ImVec4(0.14f, 0.18f, 0.26f, 1.00f);
        c[ImGuiCol_MenuBarBg]          = ImVec4(0.09f, 0.10f, 0.13f, 1.00f);
        c[ImGuiCol_FrameBg]            = ImVec4(0.17f, 0.19f, 0.24f, 1.00f);
        c[ImGuiCol_FrameBgHovered]     = ImVec4(0.23f, 0.26f, 0.33f, 1.00f);
        c[ImGuiCol_FrameBgActive]      = ImVec4(0.27f, 0.32f, 0.42f, 1.00f);
        c[ImGuiCol_Button]             = ImVec4(0.20f, 0.25f, 0.34f, 1.00f);
        c[ImGuiCol_ButtonHovered]      = ImVec4(0.27f, 0.35f, 0.48f, 1.00f);
        c[ImGuiCol_ButtonActive]       = ImVec4(0.33f, 0.43f, 0.58f, 1.00f);
        c[ImGuiCol_Header]             = ImVec4(0.20f, 0.26f, 0.36f, 0.85f);
        c[ImGuiCol_HeaderHovered]      = ImVec4(0.26f, 0.35f, 0.48f, 0.95f);
        c[ImGuiCol_HeaderActive]       = ImVec4(0.30f, 0.41f, 0.56f, 1.00f);
        c[ImGuiCol_Separator]          = ImVec4(0.22f, 0.24f, 0.30f, 0.80f);
        c[ImGuiCol_SliderGrab]         = ImVec4(0.35f, 0.58f, 0.85f, 1.00f);
        c[ImGuiCol_SliderGrabActive]   = ImVec4(0.45f, 0.68f, 0.95f, 1.00f);
        c[ImGuiCol_CheckMark]          = ImVec4(0.42f, 0.72f, 0.98f, 1.00f);

        // инициализируем официальный рендер-бэкенд ImGui для шейдеров GLSL версии 330
        ImGui_ImplOpenGL3_Init("#version 330");

        LOG_INFO("ImGuiLayer initialised.");
    }

    void ImGuiLayer::Shutdown() {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui::DestroyContext();
        s_Window = nullptr;
        LOG_INFO("ImGuiLayer shut down.");
    }

    // прокидывает события окна из SFML напрямую в систему ввода ImGuiIO
    void ImGuiLayer::ProcessEvent(const sf::Event& event) {
        ImGuiIO& io = ImGui::GetIO();

        // нажатие и отпускание кнопок мыши
        if (const auto* mb = event.getIf<sf::Event::MouseButtonPressed>()) {
            int button = static_cast<int>(mb->button);
            if (button >= 0 && button < 5)
                io.AddMouseButtonEvent(button, true);
        }
        if (const auto* mb = event.getIf<sf::Event::MouseButtonReleased>()) {
            int button = static_cast<int>(mb->button);
            if (button >= 0 && button < 5)
                io.AddMouseButtonEvent(button, false);
        }

        // прокрутка колеса мыши
        if (const auto* ms = event.getIf<sf::Event::MouseWheelScrolled>()) {
            io.AddMouseWheelEvent(0.0f, ms->delta);
        }

        // перемещение курсора мыши
        if (const auto* mm = event.getIf<sf::Event::MouseMoved>()) {
            io.AddMousePosEvent(static_cast<float>(mm->position.x),
                                static_cast<float>(mm->position.y));
        }

        // нажатия клавиш и модификаторов (Ctrl, Shift, Alt, Cmd)
        if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
            ImGuiKey imk = SFMLKeyToImGui(kp->code);
            if (imk != ImGuiKey_None) io.AddKeyEvent(imk, true);
            io.AddKeyEvent(ImGuiMod_Ctrl,  kp->control);
            io.AddKeyEvent(ImGuiMod_Shift, kp->shift);
            io.AddKeyEvent(ImGuiMod_Alt,   kp->alt);
            io.AddKeyEvent(ImGuiMod_Super, kp->system);
        }
        if (const auto* kr = event.getIf<sf::Event::KeyReleased>()) {
            ImGuiKey imk = SFMLKeyToImGui(kr->code);
            if (imk != ImGuiKey_None) io.AddKeyEvent(imk, false);
        }

        // посимвольный ввод текста для полей ImGui::InputText
        if (const auto* ti = event.getIf<sf::Event::TextEntered>()) {
            if (ti->unicode > 0 && ti->unicode < 0x10000)
                io.AddInputCharacter(ti->unicode);
        }
    }

    // подготавливает ImGui к построению виджетов в новом кадре
    void ImGuiLayer::Begin() {
        ImGuiIO& io = ImGui::GetIO();

        // синхронизируем размер холста ImGui с актуальным размером окна
        if (s_Window) {
            auto size = s_Window->getSize();
            io.DisplaySize = ImVec2(static_cast<float>(size.x), static_cast<float>(size.y));
        }

        // замеряем время с прошлого кадра для анимаций курсора и скролла в ImGui
        static sf::Clock clock;
        io.DeltaTime = clock.restart().asSeconds();
        if (io.DeltaTime <= 0.0f) io.DeltaTime = 1.0f / 60.0f;

        ImGui_ImplOpenGL3_NewFrame();
        ImGui::NewFrame();
    }

    // компилирует списки вершин всех окон ImGui и рисует их поверх экрана через OpenGL
    void ImGuiLayer::End() {
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    }

    bool ImGuiLayer::WantCaptureKeyboard() {
        return ImGui::GetIO().WantCaptureKeyboard;
    }

    bool ImGuiLayer::WantCaptureMouse() {
        return ImGui::GetIO().WantCaptureMouse;
    }

}
