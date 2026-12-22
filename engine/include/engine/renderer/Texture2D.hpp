#pragma once

#include <string>
#include <cstdint>

namespace Engine {

    /// @brief Обёртка над 2D-текстурой OpenGL, загружаемой через stb_image.
    ///
    /// Также поддерживает создание текстуры из сырых пикселей (например,
    /// белый пиксель 1×1 для отрисовки сплошным цветом).
    class Texture2D {
    public:
        /// Загрузить из файла изображения (PNG, JPG, BMP, TGA и др.).
        explicit Texture2D(const std::string& path);

        /// Создать из сырых данных пикселей в формате RGBA.
        Texture2D(uint32_t width, uint32_t height, const void* data);

        ~Texture2D();

        Texture2D(const Texture2D&) = delete;
        Texture2D& operator=(const Texture2D&) = delete;

        void Bind(uint32_t slot = 0)   const;
        void Unbind()                  const;

        int      GetWidth()    const { return m_Width;  }
        int      GetHeight()   const { return m_Height; }
        uint32_t GetID()       const { return m_RendererID; }

    private:
        uint32_t    m_RendererID = 0;
        int         m_Width      = 0;
        int         m_Height     = 0;
        int         m_Channels   = 0;
        std::string m_FilePath;
    };

} // namespace Engine
