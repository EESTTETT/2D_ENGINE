#pragma once

#include "engine/renderer/Texture2D.hpp"
#include "engine/physics/PhysicsWorld.hpp"

#include <glm/glm.hpp>
#include <string>

namespace Engine {

    // Тег
    /// Читаемое имя сущности.
    struct TagComponent {
        std::string Name = "Entity";
    };

    // Трансформация
    /// 2D-позиция, поворот (в градусах) и масштаб.
    struct TransformComponent {
        glm::vec2 Position = {0.0f, 0.0f};
        float     Rotation = 0.0f;            // градусы
        glm::vec2 Scale    = {1.0f, 1.0f};
    };

    // Спрайт
    /// Данные для рендеринга: цвет/оттенок и опциональная текстура.
    struct SpriteComponent {
        glm::vec4  Color   = {1.0f, 1.0f, 1.0f, 1.0f};
        Texture2D* Texture = nullptr;         // nullptr = сплошной цвет
    };

    // Твёрдое тело
    /// Физическое тело Box2D, привязанное к сущности.
    struct RigidBodyComponent {
        BodyType  Type        = BodyType::Static;
        b2BodyId  BodyId      = {};
        glm::vec2 HalfSize    = {0.5f, 0.5f};
        float     Density     = 1.0f;
        float     Friction    = 0.3f;
        bool      Initialized = false;
    };

} // namespace Engine
