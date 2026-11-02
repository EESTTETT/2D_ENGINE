#pragma once

#include "engine/renderer/Texture2D.hpp"

#include <glm/glm.hpp>

namespace Engine {

    /// @brief Region of a sprite sheet (atlas) texture.
    ///
    /// Stores UV coordinates for a rectangular sub-region of a Texture2D,
    /// used by Renderer2D::DrawQuad for tile maps and sprite animations.
    ///
    /// Usage (16×16 pixel cells in a 256×256 atlas):
    ///   SubTexture2D grass = SubTexture2D::CreateFromGrid(atlas, {0,0}, {16,16});
    ///   SubTexture2D stone = SubTexture2D::CreateFromGrid(atlas, {1,0}, {16,16});
    ///   Renderer2D::DrawQuad({0,0}, {1,1}, grass);
    class SubTexture2D {
    public:
        /// Construct from explicit UV bounds (normalized 0..1).
        SubTexture2D(const Texture2D& texture,
                     const glm::vec2& uvMin, const glm::vec2& uvMax);

        /// Create from grid coordinates.
        /// @param coords   Column/row index (0-based) in the grid.
        /// @param cellSize Pixel size of one cell (e.g. {16,16}).
        /// @param spriteSize Number of cells this sprite spans (default {1,1}).
        static SubTexture2D CreateFromGrid(const Texture2D& texture,
                                           const glm::vec2& coords,
                                           const glm::vec2& cellSize,
                                           const glm::vec2& spriteSize = {1.0f, 1.0f});

        const Texture2D& GetTexture() const { return m_Texture; }
        const glm::vec2* GetTexCoords() const { return m_TexCoords; }

    private:
        const Texture2D& m_Texture;
        glm::vec2 m_TexCoords[4];  // BL, BR, TR, TL
    };

} // namespace Engine
