#pragma once

#include "engine/renderer/Camera2D.hpp"
#include "engine/renderer/Shader.hpp"
#include "engine/renderer/Buffer.hpp"
#include "engine/renderer/Texture2D.hpp"
#include "engine/renderer/SubTexture2D.hpp"

#include <glm/glm.hpp>
#include <memory>
#include <array>

namespace Engine {

    /// @brief Statistics for the current frame's rendering.
    struct RenderStats {
        uint32_t DrawCalls = 0;
        uint32_t QuadCount = 0;
    };

    /// @brief High-performance batched 2D renderer.
    ///
    /// Accumulates quads into a CPU-side buffer and flushes them in
    /// a single draw call per texture-group.  Supports up to 16
    /// texture slots per batch and up to MaxQuads quads per flush.
    class Renderer2D {
    public:
        Renderer2D() = delete;

        static void Init();
        static void Shutdown();

        static void BeginScene(const Camera2D& camera);
        static void EndScene();
        static void Flush();

        // ── Draw calls ──────────────────────────────────────────────
        static void DrawQuad(const glm::vec2& position,
                             const glm::vec2& size,
                             const glm::vec4& color);

        static void DrawQuad(const glm::vec2& position,
                             const glm::vec2& size,
                             const Texture2D& texture,
                             const glm::vec4& tintColor = glm::vec4(1.0f));

        static void DrawRotatedQuad(const glm::vec2& position,
                                    const glm::vec2& size,
                                    float angleDeg,
                                    const glm::vec4& color);

        static void DrawRotatedQuad(const glm::vec2& position,
                                    const glm::vec2& size,
                                    float angleDeg,
                                    const Texture2D& texture,
                                    const glm::vec4& tintColor = glm::vec4(1.0f));

        /// Sprite-sheet quad (SubTexture2D).
        static void DrawQuad(const glm::vec2& position,
                             const glm::vec2& size,
                             const SubTexture2D& subTexture,
                             const glm::vec4& tintColor = glm::vec4(1.0f));

        /// Rotated sprite-sheet quad.
        static void DrawRotatedQuad(const glm::vec2& position,
                                    const glm::vec2& size,
                                    float angleDeg,
                                    const SubTexture2D& subTexture,
                                    const glm::vec4& tintColor = glm::vec4(1.0f));

        // ── Stats ───────────────────────────────────────────────────
        static RenderStats GetStats();
        static void ResetStats();

        static constexpr uint32_t MaxQuads        = 10000;
        static constexpr uint32_t MaxVertices      = MaxQuads * 4;
        static constexpr uint32_t MaxIndices       = MaxQuads * 6;
        static constexpr uint32_t MaxTextureSlots  = 16;

    private:
        static void StartBatch();
        static void NextBatch();

        struct QuadVertex {
            glm::vec2 Position;
            glm::vec2 TexCoord;
            glm::vec4 Color;
            float     TexIndex;
        };

        struct RendererData {
            std::unique_ptr<VertexArray>  QuadVAO;
            std::unique_ptr<VertexBuffer> QuadVBO;  // dynamic
            std::unique_ptr<Shader>       BatchShader;
            std::unique_ptr<Texture2D>    WhiteTexture;

            QuadVertex* QuadVertexBufferBase = nullptr;  // heap-allocated CPU buffer
            QuadVertex* QuadVertexBufferPtr  = nullptr;  // current write position
            uint32_t    QuadIndexCount       = 0;

            std::array<const Texture2D*, MaxTextureSlots> TextureSlots{};
            uint32_t TextureSlotIndex = 1; // 0 = white texture

            RenderStats Stats;
        };

        static RendererData s_Data;
    };

} // namespace Engine
