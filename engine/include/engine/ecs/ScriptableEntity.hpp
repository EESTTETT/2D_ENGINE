#pragma once

#include "engine/ecs/Entity.hpp"

namespace Engine {

    /// @brief Base class for entity behaviour scripts (native C++).
    ///
    /// Subclass this and override the virtual methods to add custom
    /// logic to an entity.  The Entity handle provides access to
    /// all components via GetComponent<T>().
    ///
    /// Example:
    ///   class PlayerController : public ScriptableEntity {
    ///       void OnUpdate(float dt) override {
    ///           auto& tc = GetComponent<TransformComponent>();
    ///           tc.Position.x += speed * dt;
    ///       }
    ///   };
    class ScriptableEntity {
    public:
        virtual ~ScriptableEntity() = default;

        /// Called once when the script is first attached and initialised.
        virtual void OnCreate() {}

        /// Called every frame with the delta time.
        virtual void OnUpdate(float dt) {}

        /// Called when the entity is destroyed.
        virtual void OnDestroy() {}

        /// Access a component on the entity this script is attached to.
        template <typename T>
        T& GetComponent() { return m_Entity.GetComponent<T>(); }

        template <typename T>
        bool HasComponent() const { return m_Entity.HasComponent<T>(); }

        Entity GetEntity() const { return m_Entity; }

    private:
        Entity m_Entity;
        friend class Scene;  // Scene sets m_Entity
    };

    /// @brief Component that attaches a native C++ script to an entity.
    ///
    /// Usage:
    ///   entity.AddComponent<NativeScriptComponent>().Bind<PlayerController>();
    struct NativeScriptComponent {
        ScriptableEntity* Instance = nullptr;

        // Function pointers for creating/destroying the script instance
        ScriptableEntity* (*CreateFunc)()  = nullptr;
        void (*DestroyFunc)(NativeScriptComponent*) = nullptr;

        /// Bind a script class to this component.
        template <typename T>
        void Bind() {
            CreateFunc = []() -> ScriptableEntity* { return new T(); };
            DestroyFunc = [](NativeScriptComponent* nsc) {
                delete nsc->Instance;
                nsc->Instance = nullptr;
            };
        }

        ~NativeScriptComponent() {
            if (Instance) {
                Instance->OnDestroy();
                delete Instance;
                Instance = nullptr;
            }
        }
    };

} // namespace Engine
