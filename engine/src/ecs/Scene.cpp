#include "engine/ecs/Scene.hpp"
#include "engine/core/Logger.hpp"
#include "engine/renderer/SubTexture2D.hpp"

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

    // ── Physics + Scripts system ─────────────────────────────────────
    void Scene::OnUpdate(float dt, PhysicsWorld& physics) {
        // 1. Initialise rigid bodies
        Each<RigidBodyComponent>([&](uint32_t id, RigidBodyComponent& rb) {
            if (rb.Initialized) return;
            if (!HasComponent<TransformComponent>(id)) return;
            auto& tc = GetComponent<TransformComponent>(id);
            rb.BodyId = physics.CreateBody(
                rb.Type, tc.Position, rb.HalfSize, rb.Density, rb.Friction);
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

    // ── Render system ───────────────────────────────────────────────
    void Scene::OnRender(const Camera2D& camera) {
        Renderer2D::BeginScene(camera);

        // Tilemaps (background)
        Each<TilemapComponent>([&](uint32_t id, TilemapComponent& tm) {
            if (!tm.TilesetTexture || tm.Tiles.empty()) return;
            if (!HasComponent<TransformComponent>(id)) return;
            auto& tc = GetComponent<TransformComponent>(id);

            for (int y = 0; y < tm.MapHeight; ++y) {
                for (int x = 0; x < tm.MapWidth; ++x) {
                    int tileIdx = tm.GetTile(x, y);
                    if (tileIdx < 0) continue;
                    int col = tileIdx % tm.TilesetColumns;
                    int row = tileIdx / tm.TilesetColumns;
                    SubTexture2D sub = SubTexture2D::CreateFromGrid(
                        *tm.TilesetTexture,
                        {static_cast<float>(col), static_cast<float>(row)},
                        tm.CellPixelSize);
                    glm::vec2 worldPos = tc.Position + glm::vec2{
                        x * tm.TileSize, y * tm.TileSize};
                    Renderer2D::DrawQuad(worldPos, {tm.TileSize, tm.TileSize}, sub);
                }
            }
        });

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
