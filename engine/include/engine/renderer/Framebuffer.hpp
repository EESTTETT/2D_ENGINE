#pragma once

#include <cstdint>

namespace Engine {

    /// @brief Внеэкранный фреймбуфер для рендеринга сцены в текстуру.
    ///
    /// Используется редактором для вывода игровой сцены во вьюпорт ImGui.
    /// Также подходит для эффектов постобработки.
    ///
    /// Использование:
    ///   Framebuffer fb(1280, 720);
    ///   fb.Bind();
    ///   // ... рендер сцены ...
    ///   fb.Unbind();
    ///   // fb.GetColorAttachmentID() -> использовать как текстуру
    class Framebuffer {
    public:
        Framebuffer(int width, int height);
        ~Framebuffer();

        Framebuffer(const Framebuffer&) = delete;
        Framebuffer& operator=(const Framebuffer&) = delete;

        /// Привязать этот фреймбуфер как цель рендеринга.
        void Bind();

        /// Отвязать (вернуться к стандартному фреймбуферу окна).
        void Unbind();

        /// Изменить размер фреймбуфера (пересоздаёт внутренние текстуры).
        void Resize(int width, int height);

        uint32_t GetColorAttachmentID() const { return m_ColorAttachment; }
        int GetWidth()  const { return m_Width;  }
        int GetHeight() const { return m_Height; }

    private:
        void Invalidate();

        uint32_t m_FBO             = 0;
        uint32_t m_ColorAttachment = 0;  // текстура OpenGL
        uint32_t m_DepthAttachment = 0;  // рендербуфер глубины/трафарета
        int      m_Width           = 0;
        int      m_Height          = 0;
    };

} // namespace Engine
