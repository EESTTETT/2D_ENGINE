#pragma once

#include <cstdint>

namespace Engine {

    /// @brief Off-screen framebuffer for rendering a scene into a texture.
    ///
    /// Used by the editor to render the game scene into an ImGui viewport.
    /// Also useful for post-processing effects.
    ///
    /// Usage:
    ///   Framebuffer fb(1280, 720);
    ///   fb.Bind();
    ///   // ... render scene ...
    ///   fb.Unbind();
    ///   // fb.GetColorAttachmentID() -> use as texture
    class Framebuffer {
    public:
        Framebuffer(int width, int height);
        ~Framebuffer();

        Framebuffer(const Framebuffer&) = delete;
        Framebuffer& operator=(const Framebuffer&) = delete;

        /// Bind this framebuffer as the render target.
        void Bind();

        /// Unbind (switch back to the default framebuffer).
        void Unbind();

        /// Resize the framebuffer (recreates internal textures).
        void Resize(int width, int height);

        uint32_t GetColorAttachmentID() const { return m_ColorAttachment; }
        int GetWidth()  const { return m_Width;  }
        int GetHeight() const { return m_Height; }

    private:
        void Invalidate();

        uint32_t m_FBO             = 0;
        uint32_t m_ColorAttachment = 0;  // GL texture
        uint32_t m_DepthAttachment = 0;  // renderbuffer
        int      m_Width           = 0;
        int      m_Height          = 0;
    };

} // namespace Engine
