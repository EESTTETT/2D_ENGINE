#include "engine/renderer/Framebuffer.hpp"
#include "engine/core/Logger.hpp"

#include <glad/gl.h>

namespace Engine {

    Framebuffer::Framebuffer(int width, int height)
        : m_Width(width), m_Height(height)
    {
        Invalidate();
    }

    // освобождает память видеокарты из-под фреймбуфера, текстуры и буфера глубины
    Framebuffer::~Framebuffer() {
        glDeleteFramebuffers(1, &m_FBO);
        glDeleteTextures(1, &m_ColorAttachment);
        glDeleteRenderbuffers(1, &m_DepthAttachment);
    }

    void Framebuffer::Invalidate() {
        // если фреймбуфер уже существовал (например изменился размер окна), сначала удаляем старые буферы
        if (m_FBO) {
            glDeleteFramebuffers(1, &m_FBO);
            glDeleteTextures(1, &m_ColorAttachment);
            glDeleteRenderbuffers(1, &m_DepthAttachment);
        }

        // создаем и активируем закадровый фреймбуфер FBO
        glGenFramebuffers(1, &m_FBO);
        glBindFramebuffer(GL_FRAMEBUFFER, m_FBO);

        // выделяем пустую RGBA8-текстуру нужного размера и прикрепляем ее к FBO как приемник цвета (COLOR_ATTACHMENT0)
        glGenTextures(1, &m_ColorAttachment);
        glBindTexture(GL_TEXTURE_2D, m_ColorAttachment);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, m_Width, m_Height, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                               GL_TEXTURE_2D, m_ColorAttachment, 0);

        // создаем вспомогательный рендербуфер на 24 бита глубины и 8 бит трафарета
        glGenRenderbuffers(1, &m_DepthAttachment);
        glBindRenderbuffer(GL_RENDERBUFFER, m_DepthAttachment);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, m_Width, m_Height);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT,
                                  GL_RENDERBUFFER, m_DepthAttachment);

        // проверяем, что драйвер OpenGL успешно собрал все части фреймбуфера
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            LOG_ERROR("Framebuffer is not complete!");
        } else {
            LOG_INFO("Framebuffer created (%dx%d)", m_Width, m_Height);
        }

        // отвязываем FBO (0 означает возврат к стандартному буферу окна)
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    // направляет весь последующий рендер OpenGL в нашу текстуру и подстраивает область вывода glViewport
    void Framebuffer::Bind() {
        glBindFramebuffer(GL_FRAMEBUFFER, m_FBO);
        glViewport(0, 0, m_Width, m_Height);
    }

    // переключает рендер обратно на экран главного окна
    void Framebuffer::Unbind() {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    // пересоздает текстуру фреймбуфера, если размеры панели Viewport изменились
    void Framebuffer::Resize(int width, int height) {
        if (width <= 0 || height <= 0 || (width == m_Width && height == m_Height))
            return;
        m_Width  = width;
        m_Height = height;
        Invalidate();
    }

}
