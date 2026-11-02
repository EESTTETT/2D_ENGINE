#include "engine/renderer/Buffer.hpp"
#include "engine/core/Logger.hpp"

#include <glad/gl.h>

namespace Engine {

    // ═════════════════════════════════════════════════════════════════
    //  ShaderDataType helpers
    // ═════════════════════════════════════════════════════════════════
    uint32_t ShaderDataTypeSize(ShaderDataType type) {
        switch (type) {
            case ShaderDataType::Float:  return 4;
            case ShaderDataType::Float2: return 4 * 2;
            case ShaderDataType::Float3: return 4 * 3;
            case ShaderDataType::Float4: return 4 * 4;
            case ShaderDataType::Int:    return 4;
            case ShaderDataType::Int2:   return 4 * 2;
            case ShaderDataType::Int3:   return 4 * 3;
            case ShaderDataType::Int4:   return 4 * 4;
            case ShaderDataType::Bool:   return 1;
            default: return 0;
        }
    }

    uint32_t ShaderDataTypeComponentCount(ShaderDataType type) {
        switch (type) {
            case ShaderDataType::Float:  return 1;
            case ShaderDataType::Float2: return 2;
            case ShaderDataType::Float3: return 3;
            case ShaderDataType::Float4: return 4;
            case ShaderDataType::Int:    return 1;
            case ShaderDataType::Int2:   return 2;
            case ShaderDataType::Int3:   return 3;
            case ShaderDataType::Int4:   return 4;
            case ShaderDataType::Bool:   return 1;
            default: return 0;
        }
    }

    // ═════════════════════════════════════════════════════════════════
    //  BufferElement
    // ═════════════════════════════════════════════════════════════════
    BufferElement::BufferElement(ShaderDataType type, const std::string& name, bool normalized)
        : Name(name), Type(type), Size(ShaderDataTypeSize(type)), Offset(0), Normalized(normalized)
    {}

    // ═════════════════════════════════════════════════════════════════
    //  BufferLayout
    // ═════════════════════════════════════════════════════════════════
    BufferLayout::BufferLayout(std::initializer_list<BufferElement> elements)
        : m_Elements(elements)
    {
        CalculateOffsetsAndStride();
    }

    void BufferLayout::CalculateOffsetsAndStride() {
        uint32_t offset = 0;
        m_Stride = 0;
        for (auto& elem : m_Elements) {
            elem.Offset = offset;
            offset += elem.Size;
        }
        m_Stride = offset;
    }

    // ═════════════════════════════════════════════════════════════════
    //  VertexBuffer (VBO)
    // ═════════════════════════════════════════════════════════════════
    VertexBuffer::VertexBuffer(const void* data, uint32_t size) {
        glGenBuffers(1, &m_RendererID);
        glBindBuffer(GL_ARRAY_BUFFER, m_RendererID);
        glBufferData(GL_ARRAY_BUFFER, size, data, data ? GL_STATIC_DRAW : GL_DYNAMIC_DRAW);
    }

    VertexBuffer::~VertexBuffer() {
        glDeleteBuffers(1, &m_RendererID);
    }

    void VertexBuffer::Bind()   const { glBindBuffer(GL_ARRAY_BUFFER, m_RendererID); }
    void VertexBuffer::Unbind() const { glBindBuffer(GL_ARRAY_BUFFER, 0); }

    // ═════════════════════════════════════════════════════════════════
    //  IndexBuffer (EBO)
    // ═════════════════════════════════════════════════════════════════
    IndexBuffer::IndexBuffer(const uint32_t* indices, uint32_t count)
        : m_Count(count)
    {
        glGenBuffers(1, &m_RendererID);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_RendererID);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, count * sizeof(uint32_t), indices, GL_STATIC_DRAW);
    }

    IndexBuffer::~IndexBuffer() {
        glDeleteBuffers(1, &m_RendererID);
    }

    void IndexBuffer::Bind()   const { glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_RendererID); }
    void IndexBuffer::Unbind() const { glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0); }

    // ═════════════════════════════════════════════════════════════════
    //  VertexArray (VAO)
    // ═════════════════════════════════════════════════════════════════
    VertexArray::VertexArray() {
        glGenVertexArrays(1, &m_RendererID);
    }

    VertexArray::~VertexArray() {
        glDeleteVertexArrays(1, &m_RendererID);
    }

    void VertexArray::Bind()   const { glBindVertexArray(m_RendererID); }
    void VertexArray::Unbind() const { glBindVertexArray(0); }

    static GLenum ShaderDataTypeToOpenGLBaseType(ShaderDataType type) {
        switch (type) {
            case ShaderDataType::Float:
            case ShaderDataType::Float2:
            case ShaderDataType::Float3:
            case ShaderDataType::Float4: return GL_FLOAT;
            case ShaderDataType::Int:
            case ShaderDataType::Int2:
            case ShaderDataType::Int3:
            case ShaderDataType::Int4:   return GL_INT;
            case ShaderDataType::Bool:   return GL_BOOL;
            default:                     return 0;
        }
    }

    void VertexArray::AddVertexBuffer(const std::shared_ptr<VertexBuffer>& vbo) {
        glBindVertexArray(m_RendererID);
        vbo->Bind();

        const auto& layout = vbo->GetLayout();
        for (const auto& element : layout) {
            glEnableVertexAttribArray(m_VertexBufferIndex);
            glVertexAttribPointer(
                m_VertexBufferIndex,
                static_cast<GLint>(ShaderDataTypeComponentCount(element.Type)),
                ShaderDataTypeToOpenGLBaseType(element.Type),
                element.Normalized ? GL_TRUE : GL_FALSE,
                static_cast<GLsizei>(layout.GetStride()),
                reinterpret_cast<const void*>(static_cast<uintptr_t>(element.Offset))
            );
            m_VertexBufferIndex++;
        }

        m_VertexBuffers.push_back(vbo);
    }

    void VertexArray::SetIndexBuffer(const std::shared_ptr<IndexBuffer>& ebo) {
        glBindVertexArray(m_RendererID);
        ebo->Bind();
        m_IndexBuffer = ebo;
    }

} // namespace Engine
