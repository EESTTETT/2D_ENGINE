#pragma once

#include "engine/ecs/Entity.hpp"

namespace Engine {

    // базовый класс для пользовательских C++ скриптов поведения
    class ScriptableEntity {
    public:
        virtual ~ScriptableEntity() = default;

        // вызывается один раз при создании экземпляра скрипта
        virtual void OnCreate() {}

        // вызывается каждый кадр, когда физика и игра не стоят на паузе
        virtual void OnUpdate(float dt) {}

        // вызывается перед удалением сущности со сцены
        virtual void OnDestroy() {}



        // шаблон для удобного получения любого компонента своей сущности прямо внутри скрипта
        template <typename T>
        T& GetComponent() { return m_Entity.GetComponent<T>(); }

        // шаблон проверки наличия компонента T у своей сущности
        template <typename T>
        bool HasComponent() const { return m_Entity.HasComponent<T>(); }

        Entity GetEntity() const { return m_Entity; }

    private:
        Entity m_Entity;
        friend class Scene;  // дает классу Scene доступ к приватному полю m_Entity
    };

    // компонент, который привязывает класс C++ скрипта к сущности в ECS
    struct NativeScriptComponent {
        ScriptableEntity* Instance = nullptr; // созданный объект скрипта в куче

        // указатели на функции создания и удаления объекта скрипта (отложенная фабрика)
        ScriptableEntity* (*CreateFunc)()  = nullptr;
        void (*DestroyFunc)(NativeScriptComponent*) = nullptr;

        // шаблон запоминает, как создать конкретный класс скрипта T (например PlayerController) через new T()
        template <typename T>
        void Bind() {
            CreateFunc = []() -> ScriptableEntity* { return new T(); };
            DestroyFunc = [](NativeScriptComponent* nsc) {
                delete nsc->Instance;
                nsc->Instance = nullptr;
            };
        }

        // деструктор автоматически очищает память скрипта при удалении компонента
        ~NativeScriptComponent() {
            if (Instance) {
                Instance->OnDestroy();
                delete Instance;
                Instance = nullptr;
            }
        }
    };

} // namespace Engine
