#include "engine/physics/PhysicsWorld.hpp"
#include "engine/core/Logger.hpp"

#include <box2d/box2d.h>

namespace Engine {

    // инициализирует структуру настроек Box2D по умолчанию, ставит гравитацию и создает физический мир
    PhysicsWorld::PhysicsWorld(const glm::vec2& gravity) {
        b2WorldDef worldDef = b2DefaultWorldDef();
        worldDef.gravity = {gravity.x, gravity.y};
        m_WorldId = b2CreateWorld(&worldDef);
        LOG_INFO("PhysicsWorld created (gravity: %.1f, %.1f)", gravity.x, gravity.y);
    }

    // уничтожает мир Box2D и все тела внутри него при выходе или перезагрузке карты
    PhysicsWorld::~PhysicsWorld() {
        b2DestroyWorld(m_WorldId);
        LOG_INFO("PhysicsWorld destroyed.");
    }

    // делает один шаг физической симуляции (4 подшага subSteps дают стабильные столкновения без проваливаний)
    void PhysicsWorld::Step(float dt, int subSteps) {
        b2World_Step(m_WorldId, dt, subSteps);
    }

    // создает физическое тело и прикрепляет к нему прямоугольную форму коллайдера
    b2BodyId PhysicsWorld::CreateBody(BodyType type,
                                      const glm::vec2& position,
                                      const glm::vec2& halfSize,
                                      float density,
                                      float friction,
                                      float angleRad,
                                      bool  fixedRotation) {
        // описываем само тело: тип (статик/динамик), позицию, начальный поворот и запрет вращения вокруг оси Z
        b2BodyDef bodyDef = b2DefaultBodyDef();
        bodyDef.type     = static_cast<b2BodyType>(type);
        bodyDef.position = {position.x, position.y};
        bodyDef.rotation = b2MakeRot(angleRad);
        bodyDef.motionLocks.angularZ = fixedRotation;

        b2BodyId bodyId = b2CreateBody(m_WorldId, &bodyDef);

        // настраиваем материал геометрии (плотность и трение поверхности)
        b2ShapeDef shapeDef = b2DefaultShapeDef();
        shapeDef.density  = density;
        shapeDef.material.friction = friction;

        // b2MakeBox строит полигон-прямоугольник по его полуширине и полувысоте
        b2Polygon box = b2MakeBox(halfSize.x, halfSize.y);
        b2CreatePolygonShape(bodyId, &shapeDef, &box);

        return bodyId;
    }

    // возвращает мировые координаты центра тела
    glm::vec2 PhysicsWorld::GetPosition(b2BodyId body) const {
        b2Vec2 pos = b2Body_GetPosition(body);
        return {pos.x, pos.y};
    }

    // возвращает текущий угол поворота тела в радианах из структуры вращения b2Rot
    float PhysicsWorld::GetRotation(b2BodyId body) const {
        b2Rot rot = b2Body_GetRotation(body);
        return b2Rot_GetAngle(rot);
    }

    // напрямую задает вектор линейной скорости тела (используется для ходьбы и прыжка игрока)
    void PhysicsWorld::SetLinearVelocity(b2BodyId body, const glm::vec2& vel) {
        b2Body_SetLinearVelocity(body, {vel.x, vel.y});
    }

    glm::vec2 PhysicsWorld::GetLinearVelocity(b2BodyId body) const {
        b2Vec2 vel = b2Body_GetLinearVelocity(body);
        return {vel.x, vel.y};
    }

    // прикладывает мгновенный импульс в центр масс тела (true будит спящее тело)
    void PhysicsWorld::ApplyImpulse(b2BodyId body, const glm::vec2& impulse) {
        b2Body_ApplyLinearImpulseToCenter(body, {impulse.x, impulse.y}, true);
    }

    // телепортирует тело в новую точку при редактировании мышкой, обнуляя накопленную скорость падения
    void PhysicsWorld::SetTransform(b2BodyId body, const glm::vec2& position, float angleRad) {
        b2Body_SetTransform(body, {position.x, position.y}, b2MakeRot(angleRad));
        b2Body_SetLinearVelocity(body, {0.0f, 0.0f});
        b2Body_SetAngularVelocity(body, 0.0f);
        b2Body_SetAwake(body, true);
    }

}
