#include "engine/editor/ImGuiLayer.hpp"
#include "engine/core/Logger.hpp"

#include <imgui.h>
#include <imgui_impl_opengl3.h>

#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>

namespace Engine {

    sf::Window* ImGuiLayer::s_Window = nullptr;

    // ── Map SFML 3 key codes to ImGui keys ──────────────────────────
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
            case K::V:         return ImGuiKey_V;
            case K::X:         return ImGuiKey_X;
            case K::Y:         return ImGuiKey_Y;
            case K::Z:         return ImGuiKey_Z;
            default:           return ImGuiKey_None;
        }
    }

    void ImGuiLayer::Init(sf::Window& window) {
        s_Window = &window;

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

        // Display size
        auto size = window.getSize();
        io.DisplaySize = ImVec2(static_cast<float>(size.x), static_cast<float>(size.y));

        // Style
        ImGui::StyleColorsDark();
        ImGuiStyle& style = ImGui::GetStyle();
        style.WindowRounding   = 4.0f;
        style.FrameRounding    = 2.0f;
        style.GrabRounding     = 2.0f;
        style.Colors[ImGuiCol_WindowBg] = ImVec4(0.12f, 0.12f, 0.14f, 1.0f);

        // Init OpenGL3 renderer backend (we handle input ourselves)
        ImGui_ImplOpenGL3_Init("#version 330");

        LOG_INFO("ImGuiLayer initialised.");
    }

    void ImGuiLayer::Shutdown() {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui::DestroyContext();
        s_Window = nullptr;
        LOG_INFO("ImGuiLayer shut down.");
    }

    void ImGuiLayer::ProcessEvent(const sf::Event& event) {
        ImGuiIO& io = ImGui::GetIO();

        // ── Mouse button ────────────────────────────────────────────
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

        // ── Mouse scroll ────────────────────────────────────────────
        if (const auto* ms = event.getIf<sf::Event::MouseWheelScrolled>()) {
            io.AddMouseWheelEvent(0.0f, ms->delta);
        }

        // ── Mouse move ──────────────────────────────────────────────
        if (const auto* mm = event.getIf<sf::Event::MouseMoved>()) {
            io.AddMousePosEvent(static_cast<float>(mm->position.x),
                                static_cast<float>(mm->position.y));
        }

        // ── Key pressed/released ────────────────────────────────────
        if (const auto* kp = event.getIf<sf::Event::KeyPressed>()) {
            ImGuiKey imk = SFMLKeyToImGui(kp->code);
            if (imk != ImGuiKey_None) io.AddKeyEvent(imk, true);
            // Modifier keys
            io.AddKeyEvent(ImGuiMod_Ctrl,  kp->control);
            io.AddKeyEvent(ImGuiMod_Shift, kp->shift);
            io.AddKeyEvent(ImGuiMod_Alt,   kp->alt);
            io.AddKeyEvent(ImGuiMod_Super, kp->system);
        }
        if (const auto* kr = event.getIf<sf::Event::KeyReleased>()) {
            ImGuiKey imk = SFMLKeyToImGui(kr->code);
            if (imk != ImGuiKey_None) io.AddKeyEvent(imk, false);
        }

        // ── Text input ──────────────────────────────────────────────
        if (const auto* ti = event.getIf<sf::Event::TextEntered>()) {
            if (ti->unicode > 0 && ti->unicode < 0x10000)
                io.AddInputCharacter(ti->unicode);
        }
    }

    void ImGuiLayer::Begin() {
        ImGuiIO& io = ImGui::GetIO();

        // Update display size (in case of resize)
        if (s_Window) {
            auto size = s_Window->getSize();
            io.DisplaySize = ImVec2(static_cast<float>(size.x), static_cast<float>(size.y));
        }

        // Estimate delta time
        static sf::Clock clock;
        io.DeltaTime = clock.restart().asSeconds();
        if (io.DeltaTime <= 0.0f) io.DeltaTime = 1.0f / 60.0f;

        ImGui_ImplOpenGL3_NewFrame();
        ImGui::NewFrame();
    }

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

} // namespace Engine
