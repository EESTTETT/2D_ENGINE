#pragma once

#include "engine/renderer/Texture2D.hpp"
#include "engine/physics/PhysicsWorld.hpp"

#include <glm/glm.hpp>
#include <string>

namespace Engine {

    // Tag
    /// Human-readable name for the entity.
    struct TagComponent {
        std::string Name = "Entity";
    };

    // Transform
    /// 2D position, rotation (degrees), and scale.
    struct TransformComponent {
        glm::vec2 Position = {0.0f, 0.0f};
        float     Rotation = 0.0f;            // degrees
        glm::vec2 Scale    = {1.0f, 1.0f};
    };

    // Sprite
    /// Render data: color tint + optional texture.
    struct SpriteComponent {
        glm::vec4  Color   = {1.0f, 1.0f, 1.0f, 1.0f};
        Texture2D* Texture = nullptr;         // nullptr = solid color
    };

    // RigidBody
    /// Box2D physics body attached to the entity.
    struct RigidBodyComponent {
        BodyType  Type        = BodyType::Static;
        b2BodyId  BodyId      = {};
        glm::vec2 HalfSize    = {0.5f, 0.5f};
        float     Density     = 1.0f;
        float     Friction    = 0.3f;
        bool      Initialized = false;
    };

} // namespace Engine
