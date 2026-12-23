#pragma once

#include "EditorLog.hpp"

#include "engine/Engine.hpp"
#include "engine/editor/ImGuiLayer.hpp"

#include <vector>

// скрипт управления игроком: наследуется от ScriptableEntity и обновляется каждый кадр сцены
class PlayerController : public Engine::ScriptableEntity {
public:
    float                 MoveSpeed       = 8.0f;
    float                 JumpImpulse     = 12.8f;
    Engine::PhysicsWorld* Physics         = nullptr;
    Engine::AudioManager* Audio           = nullptr;
    bool*                 PanPausedFollow = nullptr;

private:
    bool  m_JumpPressedLastFrame = false; // защита от автоповтора прыжка при удержании пробела
    int   m_JumpsLeft            = 2;     // остаток прыжков для механики двойного прыжка
    float m_CoyoteTimer          = 0.0f;  // короткое окно времени, позволяющее прыгнуть сразу после схода с края платформы

    // проверяет, стоит ли персонаж ногами на твердой поверхности
    bool CheckGrounded(b2BodyId bodyId, const glm::vec2& vel) {
        if (!Physics) return false;
        if (vel.y > 0.5f) return false; // если уже летим вверх в прыжке, считаем что персонаж в воздухе

        b2WorldId worldId = Physics->GetWorldId();

        // 1. проверяем прямые физические контакты тела в Box2D по направлению нормали столкновения
        int capacity = b2Body_GetContactCapacity(bodyId);
        if (capacity > 0) {
            std::vector<b2ContactData> contacts(capacity);
            int count = b2Body_GetContactData(bodyId, contacts.data(), capacity);
            for (int i = 0; i < count; ++i) {
                b2Vec2 normal = contacts[i].manifold.normal;
                b2BodyId bodyA = b2Shape_GetBody(contacts[i].shapeIdA);
                if (B2_ID_EQUALS(bodyA, bodyId)) {
                    if (normal.y < -0.3f) return true;
                } else {
                    if (normal.y > 0.3f) return true;
                }
            }
        }

        // 2. дополнительно пускаем 3 коротких луча вниз (слева, по центру и справа под ногами) через b2World_CastRayClosest,
        // чтобы прыжок надежно срабатывал даже на стыках платформ и поверх ящиков
        b2Vec2 pos = b2Body_GetPosition(bodyId);
        b2QueryFilter filter = b2DefaultQueryFilter();
        float halfW = 0.40f;
        float startY = pos.y - 0.40f;
        float rayLen = 0.25f;

        float offsets[3] = {-halfW, 0.0f, halfW};
        for (float ox : offsets) {
            b2RayResult r = b2World_CastRayClosest(worldId, {pos.x + ox, startY}, {0.0f, -rayLen}, filter);
            if (B2_IS_NON_NULL(r.shapeId)) {
                b2BodyId hit = b2Shape_GetBody(r.shapeId);
                if (!B2_ID_EQUALS(hit, bodyId)) {
                    return true;
                }
            }
        }

        return false;
    }

public:
    void OnCreate() override { EditorLog::Add("[INFO] PlayerController ready with Double Jump."); }

    void OnUpdate(float dt) override {
        if (!Physics || !HasComponent<Engine::RigidBodyComponent>()) return;
        auto& rb = GetComponent<Engine::RigidBodyComponent>();
        if (!rb.Initialized) return;

        // игнорируем кнопки движения, если пользователь сейчас печатает текст в поле ввода ImGui
        if (Engine::ImGuiLayer::WantCaptureKeyboard()) return;

        // считываем клавиши движения влево, вправо и прыжка (работают и WASD, и стрелки)
        bool moveLeft  = Engine::Input::IsKeyPressed(sf::Keyboard::Key::A) ||
                         Engine::Input::IsKeyPressed(sf::Keyboard::Key::Left);
        bool moveRight = Engine::Input::IsKeyPressed(sf::Keyboard::Key::D) ||
                         Engine::Input::IsKeyPressed(sf::Keyboard::Key::Right);
        bool jumpKey   = Engine::Input::IsKeyPressed(sf::Keyboard::Key::Space) ||
                         Engine::Input::IsKeyPressed(sf::Keyboard::Key::W) ||
                         Engine::Input::IsKeyPressed(sf::Keyboard::Key::Up);

        // как только игрок начал двигаться сам, возвращаем автоматическое слежение камеры за ним
        if ((moveLeft || moveRight || jumpKey) && PanPausedFollow) {
            *PanPausedFollow = false;
        }

        // задаем горизонтальную скорость или плавно гасим инерцию при отпускании клавиш
        glm::vec2 vel = Physics->GetLinearVelocity(rb.BodyId);
        if (moveLeft && !moveRight)      vel.x = -MoveSpeed;
        else if (moveRight && !moveLeft) vel.x =  MoveSpeed;
        else                             vel.x *= 0.85f;

        // обновляем статус касания земли и таймер coyote time (0.12 секунды запаса после схода с уступа)
        bool isGrounded = CheckGrounded(rb.BodyId, vel);
        if (isGrounded) {
            m_CoyoteTimer = 0.12f;
            m_JumpsLeft = 2; // восстанавливаем оба прыжка при приземлении
        } else {
            if (m_CoyoteTimer > 0.0f) {
                m_CoyoteTimer -= dt;
            }
        }

        // обработка первого прыжка с земли и второго прыжка в воздухе
        if (jumpKey) {
            if (!m_JumpPressedLastFrame) {
                // обычный прыжок с земли
                if (isGrounded || m_CoyoteTimer > 0.0f) {
                    vel.y = JumpImpulse;
                    if (Audio) Audio->PlaySound("jump");
                    m_CoyoteTimer = 0.0f;
                    m_JumpsLeft = 1;
                }
                // второй прыжок в воздухе (чуть слабее первого)
                else if (m_JumpsLeft > 0) {
                    vel.y = JumpImpulse * 0.78f;
                    if (Audio) Audio->PlaySound("jump");
                    m_JumpsLeft = 0;
                }
            }
            m_JumpPressedLastFrame = true;
        } else {
            m_JumpPressedLastFrame = false;
        }

        // передаем рассчитанную скорость физическому телу в Box2D
        Physics->SetLinearVelocity(rb.BodyId, vel);
    }
};
