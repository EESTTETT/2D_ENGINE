#include "engine/renderer/Renderer2D.hpp"
#include "engine/core/Logger.hpp"

#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace Engine {

    Renderer2D::RendererData Renderer2D::s_Data;

    void Renderer2D::Init() {
        // включаем альфа смешивание в OpenGL, чтобы работала прозрачность PNG-текстур (например у круглых монет)
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        // заранее заполняем индексы двух треугольников (0,1,2 и 2,3,0) для всех 10 000 возможных квадов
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

        // создаем VAO, пустой динамический VBO под вершины и статический EBO с индексами
        s_Data.QuadVAO = std::make_unique<VertexArray>();

        auto vbo = std::make_shared<VertexBuffer>(nullptr, MaxVertices * sizeof(QuadVertex));
        vbo->SetLayout({
            { ShaderDataType::Float2, "a_Position" },
            { ShaderDataType::Float2, "a_TexCoord" },
            { ShaderDataType::Float4, "a_Color"    },
            { ShaderDataType::Float,  "a_TexIndex" }
        });
        s_Data.QuadVAO->AddVertexBuffer(vbo);

        auto ebo = std::make_shared<IndexBuffer>(indices.get(), MaxIndices);
        s_Data.QuadVAO->SetIndexBuffer(ebo);

        // выделяем массив вершин в оперативной памяти, куда будем быстро дописывать квады в течение кадра
        s_Data.QuadVertexBufferBase = new QuadVertex[MaxVertices];

        // компилируем шейдер пакетного рендеринга и привязываем массив сэмплеров u_Textures[0..15] к слотам 0..15
        s_Data.BatchShader = std::make_unique<Shader>(
            "assets/shaders/batch.vert",
            "assets/shaders/batch.frag"
        );
        s_Data.BatchShader->Bind();
        int samplers[MaxTextureSlots];
        for (int i = 0; i < static_cast<int>(MaxTextureSlots); ++i)
            samplers[i] = i;
        // glUniform1iv передает сразу весь массив номеров текстурных слотов во фрагментный шейдер
        glUniform1iv(glGetUniformLocation(s_Data.BatchShader->GetID(), "u_Textures"),
                     MaxTextureSlots, samplers);

        // создаем белую текстуру 1x1 пиксель (0xFFFFFFFF) в слоте 0: при умножении белого на цвет получается чистый цветной квад
        uint32_t whitePixel = 0xFFFFFFFF;
        s_Data.WhiteTexture = std::make_unique<Texture2D>(1, 1, &whitePixel);
        s_Data.TextureSlots[0] = s_Data.WhiteTexture.get();

        LOG_INFO("Renderer2D initialised (batch mode, max %u quads/flush).", MaxQuads);
    }

    // очищает выделенную память и ресурсы OpenGL при закрытии приложения
    void Renderer2D::Shutdown() {
        delete[] s_Data.QuadVertexBufferBase;
        s_Data.QuadVertexBufferBase = nullptr;
        s_Data.QuadVAO.reset();
        s_Data.BatchShader.reset();
        s_Data.WhiteTexture.reset();
        LOG_INFO("Renderer2D shut down.");
    }

    // активирует шейдер, загружает в него матрицу камеры и готовит пустой пакет для записи квадов
    void Renderer2D::BeginScene(const Camera2D& camera) {
        s_Data.BatchShader->Bind();
        s_Data.BatchShader->SetMat4("u_ViewProjection", camera.GetViewProjectionMatrix());
        StartBatch();
    }

    // ставит указатель записи вершин обратно в начало массива на CPU
    void Renderer2D::StartBatch() {
        s_Data.QuadIndexCount       = 0;
        s_Data.QuadVertexBufferPtr  = s_Data.QuadVertexBufferBase;
        s_Data.TextureSlotIndex     = 1; // слот 0 всегда занят белой текстурой
    }

    void Renderer2D::EndScene() {
        Flush();
    }

    // отправляет все накопленные в массиве вершины на видеокарту и рисует их за один вызов
    void Renderer2D::Flush() {
        if (s_Data.QuadIndexCount == 0)
            return; // если в пакете нет ни одного квада, ничего не делаем

        // считаем, сколько именно байт вершин мы успели записать в этом пакете
        uint32_t dataSize = static_cast<uint32_t>(
            reinterpret_cast<uint8_t*>(s_Data.QuadVertexBufferPtr) -
            reinterpret_cast<uint8_t*>(s_Data.QuadVertexBufferBase)
        );

        // glBufferSubData копирует заполненную часть массива из оперативной памяти в динамический VBO на видеокарте
        auto& vbos = s_Data.QuadVAO->GetVertexBuffers();
        vbos[0]->Bind();
        glBufferSubData(GL_ARRAY_BUFFER, 0, dataSize, s_Data.QuadVertexBufferBase);

        // привязываем задействованные текстуры к их слотам, а пустые слоты закрываем белой текстурой для драйвера macOS
        for (uint32_t i = 0; i < s_Data.TextureSlotIndex; ++i) {
            s_Data.TextureSlots[i]->Bind(i);
        }
        for (uint32_t i = s_Data.TextureSlotIndex; i < MaxTextureSlots; ++i) {
            s_Data.WhiteTexture->Bind(i);
        }

        // glDrawElements дает команду видеокарте нарисовать все треугольники пакета разом по буферу индексов
        s_Data.QuadVAO->Bind();
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(s_Data.QuadIndexCount),
                       GL_UNSIGNED_INT, nullptr);

        s_Data.Stats.DrawCalls++;
    }

    // если текущий пакет заполнился до предела, рисуем его и начинаем новый
    void Renderer2D::NextBatch() {
        Flush();
        StartBatch();
    }

    // проверяет, добавлена ли уже эта текстура в текущий пакет; если нет, выделяет ей новый слот
    float Renderer2D::ResolveTextureSlot(const Texture2D& texture) {
        for (uint32_t i = 1; i < s_Data.TextureSlotIndex; ++i) {
            if (s_Data.TextureSlots[i]->GetID() == texture.GetID())
                return static_cast<float>(i);
        }
        if (s_Data.TextureSlotIndex >= MaxTextureSlots)
            NextBatch();
        float texIndex = static_cast<float>(s_Data.TextureSlotIndex);
        s_Data.TextureSlots[s_Data.TextureSlotIndex++] = &texture;
        return texIndex;
    }

    // шаблонная вспомогательная функция (шаблон нужен, чтобы не дублировать приватный тип RendererData в сигнатуре):
    // считает координаты 4 углов прямоугольника (с учетом поворота на синус/косинус) и дописывает 4 вершины в буфер
    template <typename T>
    static void AddQuadVertices(T& data,
                                const glm::vec2& position,
                                const glm::vec2& size,
                                float angleDeg,
                                float texIndex,
                                const glm::vec4& color) {
        float hw = size.x * 0.5f;
        float hh = size.y * 0.5f;

        // локальные смещения 4 углов относительно центра прямоугольника
        glm::vec2 corners[4] = {
            {-hw, -hh}, { hw, -hh}, { hw,  hh}, {-hw,  hh}
        };

        // если задан угол, поворачиваем каждый угол по стандартной 2D-формуле вращения
        if (angleDeg != 0.0f) {
            float rad = glm::radians(angleDeg);
            float c = std::cos(rad), s = std::sin(rad);
            for (auto& corner : corners)
                corner = {corner.x * c - corner.y * s, corner.x * s + corner.y * c};
        }

        // стандартные UV-координаты углов текстуры (от левого нижнего к левому верхнему)
        constexpr glm::vec2 texCoords[4] = {
            {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}
        };

        // записываем 4 вершины подряд и сдвигаем указатель буфера вперед
        for (int i = 0; i < 4; ++i) {
            data.QuadVertexBufferPtr->Position = position + corners[i];
            data.QuadVertexBufferPtr->TexCoord = texCoords[i];
            data.QuadVertexBufferPtr->Color    = color;
            data.QuadVertexBufferPtr->TexIndex = texIndex;
            data.QuadVertexBufferPtr++;
        }

        // один квад состоит из 2 треугольников, то есть использует 6 индексов
        data.QuadIndexCount += 6;
        data.Stats.QuadCount++;
    }

    void Renderer2D::DrawQuad(const glm::vec2& position,
                              const glm::vec2& size,
                              const glm::vec4& color) {
        DrawRotatedQuad(position, size, 0.0f, color);
    }

    void Renderer2D::DrawQuad(const glm::vec2& position,
                              const glm::vec2& size,
                              const Texture2D& texture,
                              const glm::vec4& tintColor) {
        DrawRotatedQuad(position, size, 0.0f, texture, tintColor);
    }

    // рисует цветной квад, используя слот 0.0f (белую текстуру 1x1)
    void Renderer2D::DrawRotatedQuad(const glm::vec2& position,
                                     const glm::vec2& size,
                                     float angleDeg,
                                     const glm::vec4& color) {
        if (s_Data.QuadIndexCount >= MaxIndices)
            NextBatch();
        AddQuadVertices(s_Data, position, size, angleDeg, 0.0f, color);
    }

    // рисует текстурированный квад, подбирая слот нужной текстуры
    void Renderer2D::DrawRotatedQuad(const glm::vec2& position,
                                     const glm::vec2& size,
                                     float angleDeg,
                                     const Texture2D& texture,
                                     const glm::vec4& tintColor) {
        if (s_Data.QuadIndexCount >= MaxIndices)
            NextBatch();
        float texIndex = ResolveTextureSlot(texture);
        AddQuadVertices(s_Data, position, size, angleDeg, texIndex, tintColor);
    }

    RenderStats Renderer2D::GetStats()  { return s_Data.Stats; }
    void Renderer2D::ResetStats()       { s_Data.Stats = {}; }

}
