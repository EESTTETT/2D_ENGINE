#pragma once

#include "engine/ecs/Entity.hpp"

namespace Engine {

    /// @brief Базовый класс для скриптов поведения сущностей (нативный C++).
    ///
    /// Унаследуйтесь от него и переопределите виртуальные методы для добавления
    /// собственной логики. Хэндл Entity даёт доступ ко всем компонентам
    /// через GetComponent<T>().
    ///
    /// Пример:
    ///   class PlayerController : public ScriptableEntity {
    ///       void OnUpdate(float dt) override {
    ///           auto& tc = GetComponent<TransformComponent>();
    ///           tc.Position.x += speed * dt;
    ///       }
    ///   };
    class ScriptableEntity {
    public:
        virtual ~ScriptableEntity() = default;

        /// Вызывается один раз при первом прикреплении и инициализации скрипта.
        virtual void OnCreate() {}

        /// Вызывается каждый кадр с шагом времени dt.
        virtual void OnUpdate(float dt) {}

        /// Вызывается при уничтожении сущности.
        virtual void OnDestroy() {}

        /// Доступ к компоненту сущности, к которой привязан этот скрипт.
        template <typename T>
        T& GetComponent() { return m_Entity.GetComponent<T>(); }

        template <typename T>
        bool HasComponent() const { return m_Entity.HasComponent<T>(); }

        Entity GetEntity() const { return m_Entity; }

    private:
        Entity m_Entity;
        friend class Scene;  // Scene устанавливает m_Entity
    };

    /// @brief Компонент, прикрепляющий нативный C++-скрипт к сущности.
    ///
    /// Использование:
    ///   entity.AddComponent<NativeScriptComponent>().Bind<PlayerController>();
    struct NativeScriptComponent {
        ScriptableEntity* Instance = nullptr;

        // Указатели на функции создания и уничтожения экземпляра скрипта
        ScriptableEntity* (*CreateFunc)()  = nullptr;
        void (*DestroyFunc)(NativeScriptComponent*) = nullptr;

        /// Привязать класс скрипта к этому компоненту.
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
