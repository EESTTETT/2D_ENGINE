#pragma once

#include <string>
#include <cstdint>

namespace Engine {

    /// @brief Wraps an OpenGL 2D texture loaded via stb_image.
    ///
    /// Also supports creating a texture from raw pixel data (e.g. a 1×1
    /// white pixel for solid-colour rendering).
    class Texture2D {
    public:
        /// Load from an image file (PNG, JPG, BMP, TGA, …).
        explicit Texture2D(const std::string& path);

        /// Create from raw RGBA pixel data.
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
