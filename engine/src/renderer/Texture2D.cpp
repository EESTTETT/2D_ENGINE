#include "engine/renderer/Texture2D.hpp"
#include "engine/core/Logger.hpp"

#include <glad/gl.h>

// stb_image — implementation compiled here (only once across the project)
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>

namespace Engine {

    // ─── Load from image file ───────────────────────────────────────
    Texture2D::Texture2D(const std::string& path)
        : m_FilePath(path)
    {
        stbi_set_flip_vertically_on_load(true);
        unsigned char* data = stbi_load(path.c_str(), &m_Width, &m_Height, &m_Channels, 0);

        if (!data) {
            LOG_ERROR("Texture2D: failed to load \"%s\" — %s", path.c_str(), stbi_failure_reason());
            return;
        }

        GLenum internalFormat = 0, dataFormat = 0;
        if (m_Channels == 4) {
            internalFormat = GL_RGBA8;
            dataFormat     = GL_RGBA;
        } else if (m_Channels == 3) {
            internalFormat = GL_RGB8;
            dataFormat     = GL_RGB;
        } else if (m_Channels == 1) {
            internalFormat = GL_R8;
            dataFormat     = GL_RED;
        }

        glGenTextures(1, &m_RendererID);
        glBindTexture(GL_TEXTURE_2D, m_RendererID);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glTexImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(internalFormat),
                     m_Width, m_Height, 0, dataFormat, GL_UNSIGNED_BYTE, data);

        stbi_image_free(data);
        LOG_INFO("Texture2D loaded: \"%s\" (%dx%d, %d ch)", path.c_str(), m_Width, m_Height, m_Channels);
    }

    // ─── Create from raw RGBA data ──────────────────────────────────
    Texture2D::Texture2D(uint32_t width, uint32_t height, const void* data)
        : m_Width(static_cast<int>(width))
        , m_Height(static_cast<int>(height))
        , m_Channels(4)
    {
        glGenTextures(1, &m_RendererID);
        glBindTexture(GL_TEXTURE_2D, m_RendererID);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                     m_Width, m_Height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    }

    Texture2D::~Texture2D() {
        glDeleteTextures(1, &m_RendererID);
    }

    void Texture2D::Bind(uint32_t slot) const {
        glActiveTexture(GL_TEXTURE0 + slot);
        glBindTexture(GL_TEXTURE_2D, m_RendererID);
    }

    void Texture2D::Unbind() const {
        glBindTexture(GL_TEXTURE_2D, 0);
    }

} // namespace Engine
