#include "engine/ecs/Scene.hpp"
#include "engine/core/Logger.hpp"

#include <glm/glm.hpp>

namespace Engine {

    // выдает новый ID, регистрирует сущность и сразу вешает на нее имя (Tag) и координаты (Transform)
    Entity Scene::CreateEntity(const std::string& name) {
        uint32_t id = m_NextID++;
        m_Entities.insert(id);
        AddComponent<TagComponent>(id, TagComponent{name}); // сразу вешаем на сущность имя (TagComponent)
        AddComponent<TransformComponent>(id); // сразу вешаем на сущность координаты (TransformComponent)
        return Entity(id, this); // id и указатель на сцену
    }



    // безопасно удаляет сущность со сцены вместе с ее физическим телом Box2D, скриптом и всеми компонентами
    void Scene::DestroyEntity(Entity entity) {
        uint32_t id = entity.GetID();
        if (HasComponent<RigidBodyComponent>(id)) {
            auto& rb = GetComponent<RigidBodyComponent>(id);
            // b2Body_IsValid проверяет, существует ли еще это тело в мире Box2D перед удалением
            if (rb.Initialized && b2Body_IsValid(rb.BodyId)) {
                b2DestroyBody(rb.BodyId);
            }
        }
        // вызываем OnDestroy у привязанного скрипта и освобождаем его память
        if (HasComponent<NativeScriptComponent>(id)) {
            auto& nsc = GetComponent<NativeScriptComponent>(id);
            if (nsc.Instance) {
                nsc.Instance->OnDestroy();
                delete nsc.Instance;
                nsc.Instance = nullptr;
            }
        }
        // удаляем записи с этим id из всех таблиц компонентов
        for (auto& [type, arr] : m_Arrays)
            arr->Remove(id);
        m_Entities.erase(id);
    }



    // главный шаг обновления сцены: физика + пользовательские скрипты
    void Scene::OnUpdate(float dt, PhysicsWorld& physics) {
        // 1. создаем тела в Box2D для всех новых или только что загруженных из JSON компонентов RigidBody
        Each<RigidBodyComponent>([&](uint32_t id, RigidBodyComponent& rb) {
            if (rb.Initialized) return;
            if (!HasComponent<TransformComponent>(id)) return;
            auto& tc = GetComponent<TransformComponent>(id);
            // сущностям со скриптом (игроку) блокируем вращение, чтобы кубик персонажа не кувыркался на углах
            bool lockRot = HasComponent<NativeScriptComponent>(id);
            rb.BodyId = physics.CreateBody(
                rb.Type, tc.Position, rb.HalfSize, rb.Density, rb.Friction,
                glm::radians(tc.Rotation), lockRot);
            rb.Initialized = true;
        });

        // 2. запускаем скрипты поведения (при первом кадре создаем объект скрипта через CreateFunc и зовем OnCreate)
        Each<NativeScriptComponent>([&](uint32_t id, NativeScriptComponent& nsc) {
            if (!nsc.Instance) {
                if (!nsc.CreateFunc) return;
                nsc.Instance = nsc.CreateFunc();
                nsc.Instance->m_Entity = Entity(id, this);
                nsc.Instance->OnCreate();
            }
            nsc.Instance->OnUpdate(dt);
        });

        // 3. рассчитываем физику и столкновения в Box2D за время кадра dt
        physics.Step(dt);

        // 4. копируем новые координаты и углы динамических тел из Box2D обратно в TransformComponent для отрисовки
        Each<RigidBodyComponent>([&](uint32_t id, RigidBodyComponent& rb) {
            if (!rb.Initialized) return;
            if (rb.Type == BodyType::Static) return;
            if (!HasComponent<TransformComponent>(id)) return;
            auto& tc = GetComponent<TransformComponent>(id);
            tc.Position = physics.GetPosition(rb.BodyId);
            tc.Rotation = glm::degrees(physics.GetRotation(rb.BodyId));
        });
    }

    

    // отрисовывает все сущности со спрайтами за один пакетный проход Renderer2D
    void Scene::OnRender(const Camera2D& camera) {
        Renderer2D::BeginScene(camera);

        Each<SpriteComponent>([&](uint32_t id, SpriteComponent& sc) {
            if (!HasComponent<TransformComponent>(id)) return;
            auto& tc = GetComponent<TransformComponent>(id);
            if (sc.Texture)
                Renderer2D::DrawRotatedQuad(tc.Position, tc.Scale, tc.Rotation, *sc.Texture, sc.Color);
            else
                Renderer2D::DrawRotatedQuad(tc.Position, tc.Scale, tc.Rotation, sc.Color);
        });

        Renderer2D::EndScene();
    }

}
