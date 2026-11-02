#include "engine/renderer/SubTexture2D.hpp"

namespace Engine {

    SubTexture2D::SubTexture2D(const Texture2D& texture,
                               const glm::vec2& uvMin, const glm::vec2& uvMax)
        : m_Texture(texture)
    {
        m_TexCoords[0] = { uvMin.x, uvMin.y };  // bottom-left
        m_TexCoords[1] = { uvMax.x, uvMin.y };  // bottom-right
        m_TexCoords[2] = { uvMax.x, uvMax.y };  // top-right
        m_TexCoords[3] = { uvMin.x, uvMax.y };  // top-left
    }

    SubTexture2D SubTexture2D::CreateFromGrid(const Texture2D& texture,
                                              const glm::vec2& coords,
                                              const glm::vec2& cellSize,
                                              const glm::vec2& spriteSize) {
        float texW = static_cast<float>(texture.GetWidth());
        float texH = static_cast<float>(texture.GetHeight());

        glm::vec2 uvMin = {
            (coords.x * cellSize.x) / texW,
            (coords.y * cellSize.y) / texH
        };
        glm::vec2 uvMax = {
            ((coords.x + spriteSize.x) * cellSize.x) / texW,
            ((coords.y + spriteSize.y) * cellSize.y) / texH
        };

        return SubTexture2D(texture, uvMin, uvMax);
    }

} // namespace Engine
