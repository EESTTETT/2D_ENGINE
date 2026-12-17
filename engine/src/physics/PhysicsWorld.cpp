#include "engine/physics/PhysicsWorld.hpp"
#include "engine/core/Logger.hpp"

#include <box2d/box2d.h>

namespace Engine {

    PhysicsWorld::PhysicsWorld(const glm::vec2& gravity) {
        b2WorldDef worldDef = b2DefaultWorldDef();
        worldDef.gravity = {gravity.x, gravity.y};
        m_WorldId = b2CreateWorld(&worldDef);
        LOG_INFO("PhysicsWorld created (gravity: %.1f, %.1f)", gravity.x, gravity.y);
    }

    PhysicsWorld::~PhysicsWorld() {
        b2DestroyWorld(m_WorldId);
        LOG_INFO("PhysicsWorld destroyed.");
    }

    void PhysicsWorld::Step(float dt, int subSteps) {
        b2World_Step(m_WorldId, dt, subSteps);
    }

    b2BodyId PhysicsWorld::CreateBody(BodyType type,
                                      const glm::vec2& position,
                                      const glm::vec2& halfSize,
                                      float density,
                                      float friction,
                                      float angleRad,
                                      bool  fixedRotation) {
        b2BodyDef bodyDef = b2DefaultBodyDef();
        bodyDef.type     = static_cast<b2BodyType>(type);
        bodyDef.position = {position.x, position.y};
        bodyDef.rotation = b2MakeRot(angleRad);
        bodyDef.motionLocks.angularZ = fixedRotation;

        b2BodyId bodyId = b2CreateBody(m_WorldId, &bodyDef);

        b2ShapeDef shapeDef = b2DefaultShapeDef();
        shapeDef.density  = density;
        shapeDef.material.friction = friction;

        b2Polygon box = b2MakeBox(halfSize.x, halfSize.y);
        b2CreatePolygonShape(bodyId, &shapeDef, &box);

        return bodyId;
    }

    glm::vec2 PhysicsWorld::GetPosition(b2BodyId body) const {
        b2Vec2 pos = b2Body_GetPosition(body);
        return {pos.x, pos.y};
    }

    float PhysicsWorld::GetRotation(b2BodyId body) const {
        b2Rot rot = b2Body_GetRotation(body);
        return b2Rot_GetAngle(rot);
    }

    void PhysicsWorld::SetLinearVelocity(b2BodyId body, const glm::vec2& vel) {
        b2Body_SetLinearVelocity(body, {vel.x, vel.y});
    }

    glm::vec2 PhysicsWorld::GetLinearVelocity(b2BodyId body) const {
        b2Vec2 vel = b2Body_GetLinearVelocity(body);
        return {vel.x, vel.y};
    }

    void PhysicsWorld::ApplyImpulse(b2BodyId body, const glm::vec2& impulse) {
        b2Vec2 pos = b2Body_GetPosition(body);
        b2Body_ApplyLinearImpulseToCenter(body, {impulse.x, impulse.y}, true);
    }

    void PhysicsWorld::SetTransform(b2BodyId body, const glm::vec2& position, float angleRad) {
        b2Body_SetTransform(body, {position.x, position.y}, b2MakeRot(angleRad));
        b2Body_SetLinearVelocity(body, {0.0f, 0.0f});
        b2Body_SetAngularVelocity(body, 0.0f);
        b2Body_SetAwake(body, true);
    }

} // namespace Engine
