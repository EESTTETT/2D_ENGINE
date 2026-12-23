#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <memory>

namespace Engine {




    // типы данных вершинных атрибутов для передачи в шейдер (позиция, цвет, UV-координаты и тд)
    enum class ShaderDataType : uint8_t {
        None = 0,
        Float, Float2, Float3, Float4,
        Int, Int2, Int3, Int4,
        Bool
    };

    // возвращает размер типа в байтах
    uint32_t ShaderDataTypeSize(ShaderDataType type);
    // возвращает количество чисел внутри типа (например у Float4 их 4)
    uint32_t ShaderDataTypeComponentCount(ShaderDataType type);





    // описание одного поля вершины в буфере (имя в шейдере, тип, размер и смещение в байтах от начала вершины)
    struct BufferElement {
        std::string    Name;
        ShaderDataType Type       = ShaderDataType::None;
        uint32_t       Size       = 0;
        uint32_t       Offset     = 0;
        bool           Normalized = false;

        BufferElement() = default;
        BufferElement(ShaderDataType type, const std::string& name, bool normalized = false);
    };





    // схема памяти одной вершины: автоматически считает смещение каждого поля (offset) и общий шаг вершины (stride)
    class BufferLayout {
    public:
        BufferLayout() = default;
        BufferLayout(std::initializer_list<BufferElement> elements);

        uint32_t GetStride() const { return m_Stride; }
        const std::vector<BufferElement>& GetElements() const { return m_Elements; }

        // методы begin/end позволяют удобно перебирать layout через цикл for (const auto& elem : layout)
        auto begin() const { return m_Elements.begin(); }
        auto end()   const { return m_Elements.end();   }

    private:
        void CalculateOffsetsAndStride();

        std::vector<BufferElement> m_Elements;
        uint32_t                   m_Stride = 0;
    };






    // вершинный буфер OpenGL (VBO): хранит массив вершин в памяти видеокарты
    class VertexBuffer {
    public:
        // если data == nullptr, создает динамический буфер для регулярного обновления каждый кадр
        VertexBuffer(const void* data, uint32_t size);
        ~VertexBuffer();

        VertexBuffer(const VertexBuffer&) = delete;
        VertexBuffer& operator=(const VertexBuffer&) = delete;

        void Bind()   const;
        void Unbind() const;

        void SetLayout(const BufferLayout& layout) { m_Layout = layout; }
        const BufferLayout& GetLayout() const      { return m_Layout; }

    private:
        uint32_t     m_RendererID = 0; // числовой ID буфера внутри OpenGL
        BufferLayout m_Layout;
    };






    // индексный буфер OpenGL (EBO): хранит порядок соединения вершин в треугольники, чтобы не дублировать общие вершины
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



    

    // объект массива вершин OpenGL (VAO): запоминает связь между VBO, разметкой атрибутов и индексным буфером EBO
    class VertexArray {
    public:
        VertexArray();
        ~VertexArray();

        VertexArray(const VertexArray&) = delete;
        VertexArray& operator=(const VertexArray&) = delete;

        void Bind()   const;
        void Unbind() const;

        // привязывает вершинный буфер и настраивает указатели атрибутов glVertexAttribPointer по его схеме
        void AddVertexBuffer(const std::shared_ptr<VertexBuffer>& vbo);
        // привязывает индексный буфер к этому VAO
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
