#pragma once

#include <glm/glm.hpp>
#include <box2d/box2d.h>

#include <vector>

namespace Engine {

    // типы физических тел (совпадают с константами Box2D)
    enum class BodyType {
        Static    = b2_staticBody,    // неподвижное тело (земля, платформы)
        Kinematic = b2_kinematicBody, // движется программно по заданной скорости без влияния сил
        Dynamic   = b2_dynamicBody    // полностью подчиняется гравитации, импульсам и столкновениям
    };

    // удобная C++ обертка над сишным физическим движком Box2D
    class PhysicsWorld {
    public:
        // создает физический мир с вектором гравитации (по умолчанию направлен вниз по Y)
        explicit PhysicsWorld(const glm::vec2& gravity = {0.0f, -9.81f});
        ~PhysicsWorld();

        PhysicsWorld(const PhysicsWorld&) = delete;
        PhysicsWorld& operator=(const PhysicsWorld&) = delete;

        // продвигает симуляцию физики вперед на dt секунд (subSteps задает точность решения контактов)
        void Step(float dt, int subSteps = 4);

        // создает прямоугольное физическое тело с нужными размерами, трением, углом и блокировкой вращения
        b2BodyId CreateBody(BodyType type,
                            const glm::vec2& position,
                            const glm::vec2& halfSize,
                            float density       = 1.0f,
                            float friction      = 0.3f,
                            float angleRad      = 0.0f,
                            bool  fixedRotation = false);

        // чтение текущих координат и угла поворота (в радианах) из Box2D
        glm::vec2 GetPosition(b2BodyId body) const;
        float     GetRotation(b2BodyId body) const;

        // управление скоростью, импульсом и мгновенным переносом тела (например при перетаскивании мышкой)
        void SetLinearVelocity(b2BodyId body, const glm::vec2& vel);
        glm::vec2 GetLinearVelocity(b2BodyId body) const;
        void ApplyImpulse(b2BodyId body, const glm::vec2& impulse);
        void SetTransform(b2BodyId body, const glm::vec2& position, float angleRad = 0.0f);

        b2WorldId GetWorldId() const { return m_WorldId; }

    private:
        b2WorldId m_WorldId; // дескриптор физического мира в Box2D v3
    };

}
