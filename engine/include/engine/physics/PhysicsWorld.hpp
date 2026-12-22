#pragma once

#include <glm/glm.hpp>
#include <box2d/box2d.h>

#include <vector>

namespace Engine {

    /// @brief Тип твёрдого тела (соответствует Box2D b2BodyType).
    enum class BodyType {
        Static    = b2_staticBody,
        Kinematic = b2_kinematicBody,
        Dynamic   = b2_dynamicBody
    };

    /// @brief C++-обёртка над C-интерфейсом физического мира Box2D v3.
    ///
    /// Управляет временем жизни b2WorldId и предоставляет удобные методы
    /// для создания тел и шага симуляции.
    ///
    /// Использование:
    ///   PhysicsWorld world({0.0f, -9.81f});
    ///   auto ground = world.CreateBody(BodyType::Static, {0,-5}, {20,1});
    ///   auto player = world.CreateBody(BodyType::Dynamic, {0, 5}, {1,1});
    ///   world.Step(dt);
    ///   glm::vec2 pos = world.GetPosition(player);
    class PhysicsWorld {
    public:
        /// Создать физический мир с заданной гравитацией (например, {0, -9.81}).
        explicit PhysicsWorld(const glm::vec2& gravity = {0.0f, -9.81f});
        ~PhysicsWorld();

        PhysicsWorld(const PhysicsWorld&) = delete;
        PhysicsWorld& operator=(const PhysicsWorld&) = delete;

        /// Выполнить шаг физической симуляции на `dt` секунд.
        void Step(float dt, int subSteps = 4);

        // Создание тел
        /// Создать прямоугольное тело в заданной позиции.
        /// @param halfSize  Половинные размеры прямоугольника (width/2, height/2).
        /// @param density   Плотность массы (имеет значение только для динамических тел).
        /// @param friction  Коэффициент трения поверхности.
        b2BodyId CreateBody(BodyType type,
                            const glm::vec2& position,
                            const glm::vec2& halfSize,
                            float density       = 1.0f,
                            float friction      = 0.3f,
                            float angleRad      = 0.0f,
                            bool  fixedRotation = false);

        // Запросы состояния
        glm::vec2 GetPosition(b2BodyId body) const;
        float     GetRotation(b2BodyId body) const;  // радианы

        // Управление телом
        void SetLinearVelocity(b2BodyId body, const glm::vec2& vel);
        glm::vec2 GetLinearVelocity(b2BodyId body) const;
        void ApplyImpulse(b2BodyId body, const glm::vec2& impulse);
        void SetTransform(b2BodyId body, const glm::vec2& position, float angleRad = 0.0f);

        b2WorldId GetWorldId() const { return m_WorldId; }

    private:
        b2WorldId m_WorldId;
    };

} // namespace Engine
