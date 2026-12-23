#pragma once

#include <cstdint>

namespace Engine {

    class Scene;  // объявление сцены

    // легкая обертка над игровым объектом (хранит только числовой ID и указатель на сцену)
    // сама сущность не хранит компоненты внутри себя, а перенаправляет все запросы в Scene

    class Entity {
    public:
        Entity() = default;
        Entity(uint32_t id, Scene* scene) : m_ID(id), m_Scene(scene) {}

        uint32_t GetID()    const { return m_ID; }
        Scene*   GetScene() const { return m_Scene; }



        // шаблон добавления любого компонента T к этой сущности (аргументы идут в конструктор T)
        template <typename T, typename... Args>
        T& AddComponent(Args&&... args);

        // шаблон получения ссылки на компонент типа T у этой сущности
        template <typename T>
        T& GetComponent();

        // шаблон проверки, есть ли у этой сущности компонент типа T
        template <typename T>
        bool HasComponent() const;

        // шаблон удаления компонента типа T у этой сущности
        template <typename T>
        void RemoveComponent();




        //перегрузка, позволяет проверять сущность на существование на сравнение
        operator bool()  const { return m_ID != 0; }
        bool operator==(const Entity& o) const { return m_ID == o.m_ID; }
        bool operator!=(const Entity& o) const { return m_ID != o.m_ID; }

    private:
        uint32_t m_ID    = 0;
        Scene*   m_Scene = nullptr;
    };

}
