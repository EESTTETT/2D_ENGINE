#pragma once

#include <cstdint>

namespace Engine {

    class Scene;  // forward declaration

    /// @brief Lightweight handle to an entity in a Scene.
    ///
    /// An Entity is just an integer ID paired with a pointer to its owning
    /// Scene.  All component access goes through the Scene.
    ///
    /// Usage:
    ///   Entity player = scene.CreateEntity("Player");
    ///   player.AddComponent<TransformComponent>(glm::vec2{0,5}, 0.0f, glm::vec2{1});
    ///   player.AddComponent<SpriteComponent>(glm::vec4{1,0.85,0.1,1});
    class Entity {
    public:
        Entity() = default;
        Entity(uint32_t id, Scene* scene) : m_ID(id), m_Scene(scene) {}

        uint32_t GetID()    const { return m_ID; }
        Scene*   GetScene() const { return m_Scene; }

        /// Add a component (constructed in-place).
        template <typename T, typename... Args>
        T& AddComponent(Args&&... args);

        /// Get a mutable reference to a component.
        template <typename T>
        T& GetComponent();

        /// Check whether this entity has a given component type.
        template <typename T>
        bool HasComponent() const;

        /// Remove a component.
        template <typename T>
        void RemoveComponent();

        operator bool()  const { return m_ID != 0; }
        bool operator==(const Entity& o) const { return m_ID == o.m_ID; }
        bool operator!=(const Entity& o) const { return m_ID != o.m_ID; }

    private:
        uint32_t m_ID    = 0;
        Scene*   m_Scene = nullptr;
    };

} // namespace Engine
