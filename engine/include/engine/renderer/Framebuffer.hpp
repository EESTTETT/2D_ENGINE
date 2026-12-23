#pragma once

#include <cstdint>

namespace Engine {

    // закадровый буфер OpenGL (FBO): позволяет рисовать игровую сцену не сразу на экран,
    // а в текстуру, которую мы потом выводим внутри окна Viewport в редакторе ImGui
    class Framebuffer {
    public:
        Framebuffer(int width, int height);
        ~Framebuffer();

        Framebuffer(const Framebuffer&) = delete;
        Framebuffer& operator=(const Framebuffer&) = delete;

        // переключает OpenGL на рисование внутрь нашей текстуры
        void Bind();

        // возвращает рисование обратно на обычный экран окна
        void Unbind();

        // меняет размер текстуры фреймбуфера под новый размер панели Viewport
        void Resize(int width, int height);

        // возвращает OpenGL ID готовой цветовой текстуры для показа в ImGui
        uint32_t GetColorAttachmentID() const { return m_ColorAttachment; }
        int GetWidth()  const { return m_Width;  }
        int GetHeight() const { return m_Height; }

    private:
        // создает или пересоздает FBO, цветовую текстуру и буфер глубины
        void Invalidate();

        uint32_t m_FBO             = 0; // ID самого объекта фреймбафера
        uint32_t m_ColorAttachment = 0; // ID текстуры, куда пишется картинка кадра
        uint32_t m_DepthAttachment = 0; // ID рендербафера глубины и трафарета
        int      m_Width           = 0;
        int      m_Height          = 0;
    };

} 
