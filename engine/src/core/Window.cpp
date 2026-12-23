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

        // запрашиваем у системы современный контекст OpenGL 3.3 Core Profile (обязательно для macOS)
        sf::ContextSettings settings;
        settings.depthBits         = 24; // 24 бита на буфер глубины
        settings.stencilBits       = 8;  // 8 бит на буфер трафарета
        settings.antiAliasingLevel = 4;  // сглаживание краев MSAA 4x
        settings.majorVersion      = 3;
        settings.minorVersion      = 3;
        settings.attributeFlags    = sf::ContextSettings::Core;

        // открываем оконный режим через конструктор SFML 3
        m_Window = std::make_unique<sf::Window>(
            sf::VideoMode({m_Data.Width, m_Data.Height}),
            m_Data.Title,
            sf::Style::Default,
            sf::State::Windowed,
            settings
        );

        // включаем вертикальную синхронизацию VSync (частота кадров подстраивается под монитор без разрывов картинки)
        m_Window->setVerticalSyncEnabled(true);
        // выводим окно на передний план
        m_Window->requestFocus();

        // gladLoadGL загружает реальные адреса всех функций OpenGL из драйвера видеокарты через SFML
        if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(sf::Context::getFunction))) {
            LOG_ERROR("Failed to initialise GLAD!");
            return;
        }

        // glGetString читает информацию о видеокарте и активной версии драйвера OpenGL
        LOG_INFO("OpenGL loaded successfully.");
        LOG_INFO("  Vendor:   %s", glGetString(GL_VENDOR));
        LOG_INFO("  Renderer: %s", glGetString(GL_RENDERER));
        LOG_INFO("  Version:  %s", glGetString(GL_VERSION));
    }

    Window::~Window() {
        LOG_INFO("Window \"%s\" destroyed.", m_Data.Title.c_str());
    }

    // меняет местами задний и передний буферы кадра (двойная буферизация), показывая готовый кадр на экране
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

    // достает одно событие из очереди окна (если очередь пуста, вернет пустой std::nullopt)
    std::optional<sf::Event> Window::PollEvents() {
        if (!m_Window) return std::nullopt;
        return m_Window->pollEvent();
    }

}
