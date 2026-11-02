#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <memory>

namespace Engine {

    // ═════════════════════════════════════════════════════════════════
    //  ShaderDataType — describes a single vertex attribute's type
    // ═════════════════════════════════════════════════════════════════
    enum class ShaderDataType : uint8_t {
        None = 0,
        Float, Float2, Float3, Float4,
        Int, Int2, Int3, Int4,
        Bool
    };

    uint32_t ShaderDataTypeSize(ShaderDataType type);
    uint32_t ShaderDataTypeComponentCount(ShaderDataType type);

    // ═════════════════════════════════════════════════════════════════
    //  BufferElement — one named attribute inside a layout
    // ═════════════════════════════════════════════════════════════════
    struct BufferElement {
        std::string    Name;
        ShaderDataType Type       = ShaderDataType::None;
        uint32_t       Size       = 0;
        uint32_t       Offset     = 0;
        bool           Normalized = false;

        BufferElement() = default;
        BufferElement(ShaderDataType type, const std::string& name, bool normalized = false);
    };

    // ═════════════════════════════════════════════════════════════════
    //  BufferLayout — ordered list of elements; computes stride/offset
    // ═════════════════════════════════════════════════════════════════
    class BufferLayout {
    public:
        BufferLayout() = default;
        BufferLayout(std::initializer_list<BufferElement> elements);

        uint32_t GetStride() const { return m_Stride; }
        const std::vector<BufferElement>& GetElements() const { return m_Elements; }

        auto begin() const { return m_Elements.begin(); }
        auto end()   const { return m_Elements.end();   }

    private:
        void CalculateOffsetsAndStride();

        std::vector<BufferElement> m_Elements;
        uint32_t                   m_Stride = 0;
    };

    // ═════════════════════════════════════════════════════════════════
    //  VertexBuffer (VBO)
    // ═════════════════════════════════════════════════════════════════
    class VertexBuffer {
    public:
        VertexBuffer(const void* data, uint32_t size);
        ~VertexBuffer();

        VertexBuffer(const VertexBuffer&) = delete;
        VertexBuffer& operator=(const VertexBuffer&) = delete;

        void Bind()   const;
        void Unbind() const;

        void SetLayout(const BufferLayout& layout) { m_Layout = layout; }
        const BufferLayout& GetLayout() const      { return m_Layout; }

    private:
        uint32_t     m_RendererID = 0;
        BufferLayout m_Layout;
    };

    // ═════════════════════════════════════════════════════════════════
    //  IndexBuffer (EBO)
    // ═════════════════════════════════════════════════════════════════
    class IndexBuffer {
    public:
        IndexBuffer(const uint32_t* indices, uint32_t count);
        ~IndexBuffer();

        IndexBuffer(const IndexBuffer&) = delete;
        IndexBuffer& operator=(const IndexBuffer&) = delete;

        void Bind()   const;
        void Unbind() const;

        uint32_t GetCount() const { return m_Count; }

    private:
        uint32_t m_RendererID = 0;
        uint32_t m_Count      = 0;
    };

    // ═════════════════════════════════════════════════════════════════
    //  VertexArray (VAO) — ties VBOs + an optional EBO together
    // ═════════════════════════════════════════════════════════════════
    class VertexArray {
    public:
        VertexArray();
        ~VertexArray();

        VertexArray(const VertexArray&) = delete;
        VertexArray& operator=(const VertexArray&) = delete;

        void Bind()   const;
        void Unbind() const;

        void AddVertexBuffer(const std::shared_ptr<VertexBuffer>& vbo);
        void SetIndexBuffer (const std::shared_ptr<IndexBuffer>&  ebo);

        const std::vector<std::shared_ptr<VertexBuffer>>& GetVertexBuffers() const { return m_VertexBuffers; }
        const std::shared_ptr<IndexBuffer>&               GetIndexBuffer()  const  { return m_IndexBuffer;   }

    private:
        uint32_t m_RendererID = 0;
        uint32_t m_VertexBufferIndex = 0;

        std::vector<std::shared_ptr<VertexBuffer>> m_VertexBuffers;
        std::shared_ptr<IndexBuffer>               m_IndexBuffer;
    };

} // namespace Engine
