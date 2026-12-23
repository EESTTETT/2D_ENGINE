#pragma once

#include "engine/renderer/Camera2D.hpp"
#include "engine/renderer/Shader.hpp"
#include "engine/renderer/Buffer.hpp"
#include "engine/renderer/Texture2D.hpp"

#include <glm/glm.hpp>
#include <memory>
#include <array>

namespace Engine {



    // счетчики производительности рендера за один кадр (выводятся в панели Controls)
    struct RenderStats {
        uint32_t DrawCalls = 0; // сколько раз вызывали отрисовку на видеокарте
        uint32_t QuadCount = 0; // сколько всего прямоугольников нарисовали
    };



    // пакетный 2D-рендерер: собирает тысячи прямоугольников в один массив на процессоре
    // и отправляет их на видеокарту одним вызовом glDrawElements вместо тысячи отдельных вызовов
    class Renderer2D {
    public:
        Renderer2D() = delete;

        static void Init();
        static void Shutdown();

        // запускает сбор нового пакета геометрии с матрицей текущей камеры
        static void BeginScene(const Camera2D& camera);
        // завершает сцену и отправляет накопленные вершины на видеокарту
        static void EndScene();
        // принудительно сбрасывает текущий пакет вершин на GPU и рисует его
        static void Flush();

        // рисование обычного цветного или текстурированного прямоугольника без поворота
        static void DrawQuad(const glm::vec2& position,
                             const glm::vec2& size,
                             const glm::vec4& color);

        static void DrawQuad(const glm::vec2& position,
                             const glm::vec2& size,
                             const Texture2D& texture,
                             const glm::vec4& tintColor = glm::vec4(1.0f));

        // рисование прямоугольника, повернутого на угол angleDeg в градусах
        static void DrawRotatedQuad(const glm::vec2& position,
                                    const glm::vec2& size,
                                    float angleDeg,
                                    const glm::vec4& color);

        static void DrawRotatedQuad(const glm::vec2& position,
                                    const glm::vec2& size,
                                    float angleDeg,
                                    const Texture2D& texture,
                                    const glm::vec4& tintColor = glm::vec4(1.0f));

        static RenderStats GetStats();
        static void ResetStats();





        // лимиты одного пакета (батча): до 10 000 квадов и до 16 разных текстур одновременно
        static constexpr uint32_t MaxQuads        = 10000;
        static constexpr uint32_t MaxVertices      = MaxQuads * 4;
        static constexpr uint32_t MaxIndices       = MaxQuads * 6;
        static constexpr uint32_t MaxTextureSlots  = 16;





    private:
        // обнуляет указатели записи перед наполнением нового пакета
        static void StartBatch();
        // рисует заполненный пакет и сразу начинает следующий, если превысили лимит квадов или текстур
        static void NextBatch();
        // находит или выделяет слот (от 1 до 15) для переданной текстуры в текущем батче
        static float ResolveTextureSlot(const Texture2D& texture);




        // данные одной вершины квада, которые уходят в вершинный шейдер
        struct QuadVertex {
            glm::vec2 Position; // мировые координаты X, Y
            glm::vec2 TexCoord; // текстурные координаты U, V (от 0 до 1)
            glm::vec4 Color;    // цвет или оттенок RGBA
            float     TexIndex; // номер текстурного слота (0 = белая текстура для сплошного цвета)
        };




        // внутреннее состояние рендерера
        struct RendererData {
            std::unique_ptr<VertexArray>  QuadVAO;
            std::unique_ptr<Shader>       BatchShader;
            std::unique_ptr<Texture2D>    WhiteTexture;

            QuadVertex* QuadVertexBufferBase = nullptr; // начало массива вершин в оперативной памяти
            QuadVertex* QuadVertexBufferPtr  = nullptr; // указатель на следующую свободную вершину
            uint32_t    QuadIndexCount       = 0;       // сколько индексов уже накопили в текущем батче

            std::array<const Texture2D*, MaxTextureSlots> TextureSlots{};
            uint32_t TextureSlotIndex = 1; // слот 0 всегда зарезервирован под белую текстуру 1x1

            RenderStats Stats;
        };

        static RendererData s_Data;
    };

} // namespace Engine
