#pragma once

#include "engine/renderer/Texture2D.hpp"
#include "engine/physics/PhysicsWorld.hpp"

#include <glm/glm.hpp>
#include <string>

namespace Engine {

    // базовые компоненты ECS: структуры хранят только данные без логики

    // текстовое имя объекта (отображается в иерархии сцены)
    struct TagComponent {
        std::string Name = "Entity";
    };

    // положение, угол поворота в градусах и размер объекта в мировых единицах
    struct TransformComponent {
        glm::vec2 Position = {0.0f, 0.0f};
        float     Rotation = 0.0f;            // угол в градусах
        glm::vec2 Scale    = {1.0f, 1.0f};
    };

    // внешний вид объекта: цвет RGBA и указатель на текстуру (если nullptr, рисуется просто цветной прямоугольник)
    struct SpriteComponent {
        glm::vec4  Color   = {1.0f, 1.0f, 1.0f, 1.0f};
        Texture2D* Texture = nullptr;
    };

    // физическое тело Box2D для столкновений и гравитации
    struct RigidBodyComponent {
        BodyType  Type        = BodyType::Static; // статичное (стена/платформа) или динамическое (игрок/ящик)
        b2BodyId  BodyId      = {};               // идентификатор тела внутри мира Box2D
        glm::vec2 HalfSize    = {0.5f, 0.5f};     // половина ширины и высоты коллайдера
        float     Density     = 1.0f;             // плотность
        float     Friction    = 0.3f;             // трение при скольжении
        bool      Initialized = false;            // создано ли уже физическое тело в Box2D
    };

}
