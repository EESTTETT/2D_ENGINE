#include "engine/ecs/Scene.hpp"
#include "engine/core/Logger.hpp"

#include <glm/glm.hpp>

namespace Engine {

    Entity Scene::CreateEntity(const std::string& name) {
        uint32_t id = m_NextID++;
        m_Entities.insert(id);
        AddComponent<TagComponent>(id, TagComponent{name});
        AddComponent<TransformComponent>(id);
        return Entity(id, this);
    }

    void Scene::DestroyEntity(Entity entity) {
        uint32_t id = entity.GetID();
        if (HasComponent<RigidBodyComponent>(id)) {
            auto& rb = GetComponent<RigidBodyComponent>(id);
            if (rb.Initialized && b2Body_IsValid(rb.BodyId)) {
                b2DestroyBody(rb.BodyId);
            }
        }
        // Call OnDestroy for scripts
        if (HasComponent<NativeScriptComponent>(id)) {
            auto& nsc = GetComponent<NativeScriptComponent>(id);
            if (nsc.Instance) {
                nsc.Instance->OnDestroy();
                delete nsc.Instance;
                nsc.Instance = nullptr;
            }
        }
        for (auto& [type, arr] : m_Arrays)
            arr->Remove(id);
        m_Entities.erase(id);
    }

    // Physics + Scripts system
    void Scene::OnUpdate(float dt, PhysicsWorld& physics) {
        // 1. Initialise rigid bodies
        Each<RigidBodyComponent>([&](uint32_t id, RigidBodyComponent& rb) {
            if (rb.Initialized) return;
            if (!HasComponent<TransformComponent>(id)) return;
            auto& tc = GetComponent<TransformComponent>(id);
            bool lockRot = HasComponent<NativeScriptComponent>(id);
            rb.BodyId = physics.CreateBody(
                rb.Type, tc.Position, rb.HalfSize, rb.Density, rb.Friction,
                glm::radians(tc.Rotation), lockRot);
            rb.Initialized = true;
        });

        // 2. Run native scripts
        Each<NativeScriptComponent>([&](uint32_t id, NativeScriptComponent& nsc) {
            if (!nsc.Instance) {
                if (!nsc.CreateFunc) return;
                nsc.Instance = nsc.CreateFunc();
                nsc.Instance->m_Entity = Entity(id, this);
                nsc.Instance->OnCreate();
            }
            nsc.Instance->OnUpdate(dt);
        });

        // 3. Step physics
        physics.Step(dt);

        // 4. Sync Transform <- RigidBody
        Each<RigidBodyComponent>([&](uint32_t id, RigidBodyComponent& rb) {
            if (!rb.Initialized) return;
            if (rb.Type == BodyType::Static) return;
            if (!HasComponent<TransformComponent>(id)) return;
            auto& tc = GetComponent<TransformComponent>(id);
            tc.Position = physics.GetPosition(rb.BodyId);
            tc.Rotation = glm::degrees(physics.GetRotation(rb.BodyId));
        });
    }

    // Render system
    void Scene::OnRender(const Camera2D& camera) {
        Renderer2D::BeginScene(camera);

        // Sprites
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

} // namespace Engine
