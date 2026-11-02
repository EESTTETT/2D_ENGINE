#pragma once

#include "engine/renderer/Texture2D.hpp"
#include "engine/physics/PhysicsWorld.hpp"

#include <glm/glm.hpp>
#include <string>
#include <vector>

namespace Engine {

    // ── Tag ─────────────────────────────────────────────────────────
    /// Human-readable name for the entity.
    struct TagComponent {
        std::string Name = "Entity";
    };

    // ── Transform ───────────────────────────────────────────────────
    /// 2D position, rotation (degrees), and scale.
    struct TransformComponent {
        glm::vec2 Position = {0.0f, 0.0f};
        float     Rotation = 0.0f;            // degrees
        glm::vec2 Scale    = {1.0f, 1.0f};
    };

    // ── Sprite ──────────────────────────────────────────────────────
    /// Render data: color tint + optional texture.
    struct SpriteComponent {
        glm::vec4  Color   = {1.0f, 1.0f, 1.0f, 1.0f};
        Texture2D* Texture = nullptr;         // nullptr = solid color
    };

    // ── RigidBody ───────────────────────────────────────────────────
    /// Box2D physics body attached to the entity.
    struct RigidBodyComponent {
        BodyType  Type        = BodyType::Static;
        b2BodyId  BodyId      = {};
        glm::vec2 HalfSize    = {0.5f, 0.5f};
        float     Density     = 1.0f;
        float     Friction    = 0.3f;
        bool      Initialized = false;
    };

    // ── Tilemap ─────────────────────────────────────────────────────
    /// Grid of tiles. Each cell stores a tile index (-1 = empty).
    struct TilemapComponent {
        int   MapWidth  = 20;
        int   MapHeight = 12;
        float TileSize  = 1.0f;
        std::vector<int> Tiles;               // size = MapWidth * MapHeight

        /// Pixel size of one cell in the tileset atlas.
        glm::vec2 CellPixelSize = {16.0f, 16.0f};
        /// Number of columns in the tileset atlas.
        int TilesetColumns = 4;
        /// Tileset atlas texture (one sheet with all tile types).
        Texture2D* TilesetTexture = nullptr;

        /// Initialise/reset the tile grid to all empty (-1).
        void Resize(int w, int h) {
            MapWidth = w; MapHeight = h;
            Tiles.assign(static_cast<size_t>(w) * h, -1);
        }

        int  GetTile(int x, int y) const {
            if (x < 0 || x >= MapWidth || y < 0 || y >= MapHeight) return -1;
            return Tiles[static_cast<size_t>(y) * MapWidth + x];
        }
        void SetTile(int x, int y, int tileIndex) {
            if (x >= 0 && x < MapWidth && y >= 0 && y < MapHeight)
                Tiles[static_cast<size_t>(y) * MapWidth + x] = tileIndex;
        }
    };

} // namespace Engine
