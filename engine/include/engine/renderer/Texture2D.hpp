#pragma once

#include <string>
#include <cstdint>

namespace Engine {

    // обертка над 2D текстурой OpenGL
    class Texture2D {
    public:
        // загружает изображение с диска (PNG, JPG и др) и отправляет пиксели в память видеокарты
        explicit Texture2D(const std::string& path);

        // создает текстуру напрямую из сырых RGBA байтов в памяти (например белый пиксель 1x1)
        Texture2D(uint32_t width, uint32_t height, const void* data);

        ~Texture2D();

        Texture2D(const Texture2D&) = delete;
        Texture2D& operator=(const Texture2D&) = delete;

        // подключает текстуру к нужному текстурному слоту видеокарты (от 0 до 15)
        void Bind(uint32_t slot = 0)   const;
        void Unbind()                  const;

        int      GetWidth()    const { return m_Width;  }
        int      GetHeight()   const { return m_Height; }
        uint32_t GetID()       const { return m_RendererID; }





    private:
        uint32_t    m_RendererID = 0; // ID текстуры в OpenGL
        int         m_Width      = 0;
        int         m_Height     = 0;
        int         m_Channels   = 0; // число цветовых каналов (3 для RGB, 4 для RGBA)
        std::string m_FilePath;
    };

} 
