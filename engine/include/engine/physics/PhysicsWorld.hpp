#pragma once

#include <glm/glm.hpp>
#include <box2d/box2d.h>

#include <vector>

namespace Engine {

    /// @brief Rigid body type (mirrors Box2D b2BodyType).
    enum class BodyType {
        Static    = b2_staticBody,
        Kinematic = b2_kinematicBody,
        Dynamic   = b2_dynamicBody
    };

    /// @brief C++ wrapper around Box2D v3's C-style physics world.
    ///
    /// Manages the b2WorldId lifetime and provides helper methods to
    /// create bodies and step the simulation.
    ///
    /// Usage:
    ///   PhysicsWorld world({0.0f, -9.81f});
    ///   auto ground = world.CreateBody(BodyType::Static, {0,-5}, {20,1});
    ///   auto player = world.CreateBody(BodyType::Dynamic, {0, 5}, {1,1});
    ///   world.Step(dt);
    ///   glm::vec2 pos = world.GetPosition(player);
    class PhysicsWorld {
    public:
        /// Create a world with the given gravity (e.g. {0, -9.81}).
        explicit PhysicsWorld(const glm::vec2& gravity = {0.0f, -9.81f});
        ~PhysicsWorld();

        PhysicsWorld(const PhysicsWorld&) = delete;
        PhysicsWorld& operator=(const PhysicsWorld&) = delete;

        /// Step the simulation forward by `dt` seconds.
        void Step(float dt, int subSteps = 4);

        // Body creation
        /// Create a box-shaped body at the given position.
        /// @param halfSize  Half-extents of the box (width/2, height/2).
        /// @param density   Mass density (only matters for dynamic bodies).
        /// @param friction  Surface friction coefficient.
        b2BodyId CreateBody(BodyType type,
                            const glm::vec2& position,
                            const glm::vec2& halfSize,
                            float density       = 1.0f,
                            float friction      = 0.3f,
                            float angleRad      = 0.0f,
                            bool  fixedRotation = false);

        // Queries
        glm::vec2 GetPosition(b2BodyId body) const;
        float     GetRotation(b2BodyId body) const;  // radians

        // Body manipulation
        void SetLinearVelocity(b2BodyId body, const glm::vec2& vel);
        glm::vec2 GetLinearVelocity(b2BodyId body) const;
        void ApplyImpulse(b2BodyId body, const glm::vec2& impulse);
        void SetTransform(b2BodyId body, const glm::vec2& position, float angleRad = 0.0f);

        b2WorldId GetWorldId() const { return m_WorldId; }

    private:
        b2WorldId m_WorldId;
    };

} // namespace Engine
