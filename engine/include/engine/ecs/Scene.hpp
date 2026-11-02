#pragma once

#include "engine/ecs/Entity.hpp"
#include "engine/ecs/Components.hpp"
#include "engine/ecs/ScriptableEntity.hpp"
#include "engine/renderer/Camera2D.hpp"
#include "engine/renderer/Renderer2D.hpp"
#include "engine/renderer/SubTexture2D.hpp"
#include "engine/physics/PhysicsWorld.hpp"

#include <set>
#include <unordered_map>
#include <typeindex>
#include <memory>
#include <functional>
#include <utility>

namespace Engine {

    class Scene {
    public:
        Scene()  = default;
        ~Scene() = default;

        Entity CreateEntity(const std::string& name = "Entity");
        void   DestroyEntity(Entity entity);

        template <typename T, typename... Args>
        T& AddComponent(uint32_t id, Args&&... args);

        template <typename T>
        T& GetComponent(uint32_t id);

        template <typename T>
        bool HasComponent(uint32_t id) const;

        template <typename T>
        void RemoveComponent(uint32_t id);

        template <typename T>
        void Each(const std::function<void(uint32_t, T&)>& func);

        void OnUpdate(float dt, PhysicsWorld& physics);
        void OnRender(const Camera2D& camera);

        const std::set<uint32_t>& GetEntities() const { return m_Entities; }
        size_t GetEntityCount() const { return m_Entities.size(); }

    private:
        struct IComponentArray {
            virtual ~IComponentArray() = default;
            virtual void Remove(uint32_t id) = 0;
        };

        template <typename T>
        struct ComponentArray : IComponentArray {
            std::unordered_map<uint32_t, T> Data;
            void Remove(uint32_t id) override { Data.erase(id); }
        };

        template <typename T>
        ComponentArray<T>& GetOrCreateArray() {
            auto idx = std::type_index(typeid(T));
            auto it  = m_Arrays.find(idx);
            if (it == m_Arrays.end()) {
                auto arr = std::make_unique<ComponentArray<T>>();
                auto* raw = arr.get();
                m_Arrays[idx] = std::move(arr);
                return *raw;
            }
            return *static_cast<ComponentArray<T>*>(it->second.get());
        }

        template <typename T>
        const ComponentArray<T>* GetArrayPtr() const {
            auto idx = std::type_index(typeid(T));
            auto it  = m_Arrays.find(idx);
            if (it == m_Arrays.end()) return nullptr;
            return static_cast<const ComponentArray<T>*>(it->second.get());
        }

        uint32_t                m_NextID = 1;
        std::set<uint32_t>      m_Entities;
        std::unordered_map<std::type_index, std::unique_ptr<IComponentArray>> m_Arrays;
    };

    // Template definitions
    template <typename T, typename... Args>
    T& Scene::AddComponent(uint32_t id, Args&&... args) {
        auto& arr = GetOrCreateArray<T>();
        arr.Data[id] = T{std::forward<Args>(args)...};
        return arr.Data[id];
    }

    template <typename T>
    T& Scene::GetComponent(uint32_t id) {
        return GetOrCreateArray<T>().Data.at(id);
    }

    template <typename T>
    bool Scene::HasComponent(uint32_t id) const {
        auto* arr = GetArrayPtr<T>();
        return arr && arr->Data.count(id);
    }

    template <typename T>
    void Scene::RemoveComponent(uint32_t id) {
        auto& arr = GetOrCreateArray<T>();
        arr.Data.erase(id);
    }

    template <typename T>
    void Scene::Each(const std::function<void(uint32_t, T&)>& func) {
        auto& arr = GetOrCreateArray<T>();
        for (auto& [id, comp] : arr.Data)
            func(id, comp);
    }

    // Entity template definitions
    template <typename T, typename... Args>
    T& Entity::AddComponent(Args&&... args) {
        return m_Scene->AddComponent<T>(m_ID, std::forward<Args>(args)...);
    }

    template <typename T>
    T& Entity::GetComponent() {
        return m_Scene->GetComponent<T>(m_ID);
    }

    template <typename T>
    bool Entity::HasComponent() const {
        return m_Scene->HasComponent<T>(m_ID);
    }

    template <typename T>
    void Entity::RemoveComponent() {
        m_Scene->RemoveComponent<T>(m_ID);
    }

} // namespace Engine
