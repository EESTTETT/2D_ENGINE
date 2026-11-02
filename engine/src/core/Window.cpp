#include "engine/core/Window.hpp"
#include "engine/core/Logger.hpp"

#include <glad/gl.h>
#include <SFML/Window.hpp>

namespace Engine {

    Window::Window(const WindowProps& props) {
        m_Data.Title  = props.Title;
        m_Data.Width  = props.Width;
        m_Data.Height = props.Height;

        LOG_INFO("Creating window: \"%s\" (%u x %u)",
                 m_Data.Title.c_str(), m_Data.Width, m_Data.Height);

        // ── OpenGL context settings (3.3 Core Profile) ──────────────
        sf::ContextSettings settings;
        settings.depthBits         = 24;
        settings.stencilBits       = 8;
        settings.antiAliasingLevel = 4;
        settings.majorVersion      = 3;
        settings.minorVersion      = 3;
        settings.attributeFlags    = sf::ContextSettings::Core;

        // ── Create the SFML 3 window ────────────────────────────────
        // SFML 3: VideoMode takes sf::Vector2u, constructor adds State param
        m_Window = std::make_unique<sf::Window>(
            sf::VideoMode({m_Data.Width, m_Data.Height}),
            m_Data.Title,
            sf::Style::Default,
            sf::State::Windowed,
            settings
        );

        m_Window->setVerticalSyncEnabled(true);
        m_Window->requestFocus();

        // ── Load OpenGL functions via GLAD 2 ────────────────────────
        // GLAD 2 uses gladLoadGL(GLADloadfunc) instead of gladLoadGLLoader
        if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(sf::Context::getFunction))) {
            LOG_ERROR("Failed to initialise GLAD!");
            return;
        }

        LOG_INFO("OpenGL loaded successfully.");
        LOG_INFO("  Vendor:   %s", glGetString(GL_VENDOR));
        LOG_INFO("  Renderer: %s", glGetString(GL_RENDERER));
        LOG_INFO("  Version:  %s", glGetString(GL_VERSION));
    }

    Window::~Window() {
        LOG_INFO("Window \"%s\" destroyed.", m_Data.Title.c_str());
    }

    void Window::OnUpdate() {
        m_Window->display();
    }

    bool Window::IsOpen() const {
        return m_Window && m_Window->isOpen();
    }

    void Window::Close() {
        if (m_Window) {
            m_Window->close();
        }
    }

    std::optional<sf::Event> Window::PollEvents() {
        if (!m_Window) return std::nullopt;
        return m_Window->pollEvent();
    }

} // namespace Engine
