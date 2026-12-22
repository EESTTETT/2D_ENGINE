#pragma once

#include <cstdint>

namespace Engine {

    class Scene;  // предварительное объявление

    /// @brief Лёгкий хэндл сущности внутри Scene.
    ///
    /// Entity — это просто целочисленный ID и указатель на владеющую
    /// сцену Scene. Весь доступ к компонентам идёт через Scene.
    ///
    /// Использование:
    ///   Entity player = scene.CreateEntity("Player");
    ///   player.AddComponent<TransformComponent>(glm::vec2{0,5}, 0.0f, glm::vec2{1});
    ///   player.AddComponent<SpriteComponent>(glm::vec4{1,0.85,0.1,1});
    class Entity {
    public:
        Entity() = default;
        Entity(uint32_t id, Scene* scene) : m_ID(id), m_Scene(scene) {}

        uint32_t GetID()    const { return m_ID; }
        Scene*   GetScene() const { return m_Scene; }

        /// Добавить компонент (создаётся на месте).
        template <typename T, typename... Args>
        T& AddComponent(Args&&... args);

        /// Получить изменяемую ссылку на компонент.
        template <typename T>
        T& GetComponent();

        /// Проверить, есть ли у сущности компонент данного типа.
        template <typename T>
        bool HasComponent() const;

        /// Удалить компонент.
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
