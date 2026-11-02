#include "engine/renderer/Renderer2D.hpp"
#include "engine/core/Logger.hpp"

#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace Engine {

    Renderer2D::RendererData Renderer2D::s_Data;

    void Renderer2D::Init() {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        // ── Pre-generate all indices (0,1,2, 2,3,0, 4,5,6, ...) ─────
        auto indices = std::make_unique<uint32_t[]>(MaxIndices);
        uint32_t offset = 0;
        for (uint32_t i = 0; i < MaxIndices; i += 6) {
            indices[i + 0] = offset + 0;
            indices[i + 1] = offset + 1;
            indices[i + 2] = offset + 2;
            indices[i + 3] = offset + 2;
            indices[i + 4] = offset + 3;
            indices[i + 5] = offset + 0;
            offset += 4;
        }

        // ── VAO + dynamic VBO + static EBO ──────────────────────────
        s_Data.QuadVAO = std::make_unique<VertexArray>();

        // Dynamic VBO — allocated but not filled yet
        s_Data.QuadVBO = std::make_unique<VertexBuffer>(nullptr, MaxVertices * sizeof(QuadVertex));
        s_Data.QuadVBO->SetLayout({
            { ShaderDataType::Float2, "a_Position" },
            { ShaderDataType::Float2, "a_TexCoord" },
            { ShaderDataType::Float4, "a_Color"    },
            { ShaderDataType::Float,  "a_TexIndex" }
        });
        // We need to use a shared_ptr for AddVertexBuffer but we also keep a raw unique_ptr.
        // Let's create a shared wrapper.
        auto vboShared = std::shared_ptr<VertexBuffer>(s_Data.QuadVBO.release(), [](VertexBuffer* p){ delete p; });
        s_Data.QuadVBO.reset(); // release ownership
        s_Data.QuadVAO->AddVertexBuffer(vboShared);

        auto ebo = std::make_shared<IndexBuffer>(indices.get(), MaxIndices);
        s_Data.QuadVAO->SetIndexBuffer(ebo);

        // Keep raw ptr to VBO for glBufferSubData
        s_Data.QuadVBO = std::unique_ptr<VertexBuffer>(nullptr); // we'll access via VAO

        // ── CPU-side vertex buffer ──────────────────────────────────
        s_Data.QuadVertexBufferBase = new QuadVertex[MaxVertices];

        // ── Batch shader ────────────────────────────────────────────
        s_Data.BatchShader = std::make_unique<Shader>(
            "assets/shaders/batch.vert",
            "assets/shaders/batch.frag"
        );
        s_Data.BatchShader->Bind();
        int samplers[MaxTextureSlots];
        for (int i = 0; i < static_cast<int>(MaxTextureSlots); ++i)
            samplers[i] = i;
        glUniform1iv(glGetUniformLocation(s_Data.BatchShader->GetID(), "u_Textures"),
                     MaxTextureSlots, samplers);

        // ── 1x1 white texture (slot 0) ──────────────────────────────
        uint32_t whitePixel = 0xFFFFFFFF;
        s_Data.WhiteTexture = std::make_unique<Texture2D>(1, 1, &whitePixel);
        s_Data.TextureSlots[0] = s_Data.WhiteTexture.get();

        LOG_INFO("Renderer2D initialised (batch mode, max %u quads/flush).", MaxQuads);
    }

    void Renderer2D::Shutdown() {
        delete[] s_Data.QuadVertexBufferBase;
        s_Data.QuadVertexBufferBase = nullptr;
        s_Data.QuadVAO.reset();
        s_Data.BatchShader.reset();
        s_Data.WhiteTexture.reset();
        LOG_INFO("Renderer2D shut down.");
    }

    void Renderer2D::BeginScene(const Camera2D& camera) {
        s_Data.BatchShader->Bind();
        s_Data.BatchShader->SetMat4("u_ViewProjection", camera.GetViewProjectionMatrix());
        StartBatch();
    }

    void Renderer2D::StartBatch() {
        s_Data.QuadIndexCount       = 0;
        s_Data.QuadVertexBufferPtr  = s_Data.QuadVertexBufferBase;
        s_Data.TextureSlotIndex     = 1; // slot 0 is always white
    }

    void Renderer2D::EndScene() {
        Flush();
    }

    void Renderer2D::Flush() {
        if (s_Data.QuadIndexCount == 0)
            return; // nothing to draw

        uint32_t dataSize = static_cast<uint32_t>(
            reinterpret_cast<uint8_t*>(s_Data.QuadVertexBufferPtr) -
            reinterpret_cast<uint8_t*>(s_Data.QuadVertexBufferBase)
        );

        // Upload vertex data
        auto& vbos = s_Data.QuadVAO->GetVertexBuffers();
        vbos[0]->Bind();
        glBufferSubData(GL_ARRAY_BUFFER, 0, dataSize, s_Data.QuadVertexBufferBase);

        // Bind all active texture slots, and fill remainder with white texture for macOS GL driver
        for (uint32_t i = 0; i < s_Data.TextureSlotIndex; ++i) {
            s_Data.TextureSlots[i]->Bind(i);
        }
        for (uint32_t i = s_Data.TextureSlotIndex; i < MaxTextureSlots; ++i) {
            s_Data.WhiteTexture->Bind(i);
        }

        // Draw
        s_Data.QuadVAO->Bind();
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(s_Data.QuadIndexCount),
                       GL_UNSIGNED_INT, nullptr);

        s_Data.Stats.DrawCalls++;
    }

    void Renderer2D::NextBatch() {
        Flush();
        StartBatch();
    }

    // ─── Internal: add 4 vertices for a quad ────────────────────────
    template <typename T>
    static void AddQuadVertices(T& data,
                                const glm::vec2& position,
                                const glm::vec2& size,
                                float angleDeg,
                                float texIndex,
                                const glm::vec4& color,
                                const glm::vec2* uvs = nullptr) {
        float hw = size.x * 0.5f;
        float hh = size.y * 0.5f;

        // Corner offsets from center
        glm::vec2 corners[4] = {
            {-hw, -hh},  // bottom-left
            { hw, -hh},  // bottom-right
            { hw,  hh},  // top-right
            {-hw,  hh}   // top-left
        };

        // Rotate if needed
        if (angleDeg != 0.0f) {
            float rad = glm::radians(angleDeg);
            float c = std::cos(rad);
            float s = std::sin(rad);
            for (auto& corner : corners) {
                float x = corner.x * c - corner.y * s;
                float y = corner.x * s + corner.y * c;
                corner = {x, y};
            }
        }

        constexpr glm::vec2 defaultUVs[4] = {
            {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}
        };
        const glm::vec2* texCoords = uvs ? uvs : defaultUVs;

        for (int i = 0; i < 4; ++i) {
            data.QuadVertexBufferPtr->Position = position + corners[i];
            data.QuadVertexBufferPtr->TexCoord = texCoords[i];
            data.QuadVertexBufferPtr->Color    = color;
            data.QuadVertexBufferPtr->TexIndex = texIndex;
            data.QuadVertexBufferPtr++;
        }

        data.QuadIndexCount += 6;
        data.Stats.QuadCount++;
    }

    // ─── DrawQuad (solid color) ─────────────────────────────────────
    void Renderer2D::DrawQuad(const glm::vec2& position,
                              const glm::vec2& size,
                              const glm::vec4& color) {
        if (s_Data.QuadIndexCount >= MaxIndices)
            NextBatch();

        AddQuadVertices(s_Data, position, size, 0.0f, 0.0f, color);
    }

    // ─── DrawQuad (textured) ────────────────────────────────────────
    void Renderer2D::DrawQuad(const glm::vec2& position,
                              const glm::vec2& size,
                              const Texture2D& texture,
                              const glm::vec4& tintColor) {
        if (s_Data.QuadIndexCount >= MaxIndices)
            NextBatch();

        float texIndex = 0.0f;
        for (uint32_t i = 1; i < s_Data.TextureSlotIndex; ++i) {
            if (s_Data.TextureSlots[i]->GetID() == texture.GetID()) {
                texIndex = static_cast<float>(i); break;
            }
        }
        if (texIndex == 0.0f) {
            if (s_Data.TextureSlotIndex >= MaxTextureSlots) NextBatch();
            texIndex = static_cast<float>(s_Data.TextureSlotIndex);
            s_Data.TextureSlots[s_Data.TextureSlotIndex] = &texture;
            s_Data.TextureSlotIndex++;
        }

        AddQuadVertices(s_Data, position, size, 0.0f, texIndex, tintColor);
    }

    // ─── DrawQuad (SubTexture2D) ────────────────────────────────────
    void Renderer2D::DrawQuad(const glm::vec2& position,
                              const glm::vec2& size,
                              const SubTexture2D& subTexture,
                              const glm::vec4& tintColor) {
        if (s_Data.QuadIndexCount >= MaxIndices)
            NextBatch();

        const auto& tex = subTexture.GetTexture();
        float texIndex = 0.0f;
        for (uint32_t i = 1; i < s_Data.TextureSlotIndex; ++i) {
            if (s_Data.TextureSlots[i]->GetID() == tex.GetID()) {
                texIndex = static_cast<float>(i); break;
            }
        }
        if (texIndex == 0.0f) {
            if (s_Data.TextureSlotIndex >= MaxTextureSlots) NextBatch();
            texIndex = static_cast<float>(s_Data.TextureSlotIndex);
            s_Data.TextureSlots[s_Data.TextureSlotIndex] = &tex;
            s_Data.TextureSlotIndex++;
        }

        AddQuadVertices(s_Data, position, size, 0.0f, texIndex, tintColor, subTexture.GetTexCoords());
    }

    void Renderer2D::DrawRotatedQuad(const glm::vec2& position,
                                     const glm::vec2& size,
                                     float angleDeg,
                                     const glm::vec4& color) {
        if (s_Data.QuadIndexCount >= MaxIndices)
            NextBatch();
        AddQuadVertices(s_Data, position, size, angleDeg, 0.0f, color);
    }

    void Renderer2D::DrawRotatedQuad(const glm::vec2& position,
                                     const glm::vec2& size,
                                     float angleDeg,
                                     const Texture2D& texture,
                                     const glm::vec4& tintColor) {
        if (s_Data.QuadIndexCount >= MaxIndices)
            NextBatch();

        float texIndex = 0.0f;
        for (uint32_t i = 1; i < s_Data.TextureSlotIndex; ++i) {
            if (s_Data.TextureSlots[i]->GetID() == texture.GetID()) {
                texIndex = static_cast<float>(i); break;
            }
        }
        if (texIndex == 0.0f) {
            if (s_Data.TextureSlotIndex >= MaxTextureSlots) NextBatch();
            texIndex = static_cast<float>(s_Data.TextureSlotIndex);
            s_Data.TextureSlots[s_Data.TextureSlotIndex] = &texture;
            s_Data.TextureSlotIndex++;
        }

        AddQuadVertices(s_Data, position, size, angleDeg, texIndex, tintColor);
    }

    // ─── DrawRotatedQuad (SubTexture2D) ─────────────────────────────
    void Renderer2D::DrawRotatedQuad(const glm::vec2& position,
                                     const glm::vec2& size,
                                     float angleDeg,
                                     const SubTexture2D& subTexture,
                                     const glm::vec4& tintColor) {
        if (s_Data.QuadIndexCount >= MaxIndices)
            NextBatch();

        const auto& tex = subTexture.GetTexture();
        float texIndex = 0.0f;
        for (uint32_t i = 1; i < s_Data.TextureSlotIndex; ++i) {
            if (s_Data.TextureSlots[i]->GetID() == tex.GetID()) {
                texIndex = static_cast<float>(i); break;
            }
        }
        if (texIndex == 0.0f) {
            if (s_Data.TextureSlotIndex >= MaxTextureSlots) NextBatch();
            texIndex = static_cast<float>(s_Data.TextureSlotIndex);
            s_Data.TextureSlots[s_Data.TextureSlotIndex] = &tex;
            s_Data.TextureSlotIndex++;
        }

        AddQuadVertices(s_Data, position, size, angleDeg, texIndex, tintColor, subTexture.GetTexCoords());
    }

    RenderStats Renderer2D::GetStats()  { return s_Data.Stats; }
    void Renderer2D::ResetStats()       { s_Data.Stats = {}; }

} // namespace Engine


