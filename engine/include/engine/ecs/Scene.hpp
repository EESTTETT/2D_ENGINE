#pragma once

#include "engine/ecs/Entity.hpp"
#include "engine/ecs/Components.hpp"
#include "engine/ecs/ScriptableEntity.hpp"
#include "engine/renderer/Camera2D.hpp"
#include "engine/renderer/Renderer2D.hpp"
#include "engine/physics/PhysicsWorld.hpp"

#include <set>
#include <unordered_map>
#include <typeindex>
#include <memory>
#include <functional>
#include <utility>

namespace Engine {

    // сцена хранит все сущности (их числ ID) и таблицы их компонентов
    // шаблоны template <typename T> нужны, чтобы не писать отдельные функции под каждый вид компонента:
    // вместо T компилятор сам подставляет нужный тип (TransformComponent, SpriteComponent и тд)
    class Scene {
    public:
        Scene()  = default;
        ~Scene() = default;

        // создает новую сущность с именем и базовой трансформацией
        Entity CreateEntity(const std::string& name = "Entity");
        // полностью удаляет сущность, ее физическое тело, скрипты и все компоненты
        void   DestroyEntity(Entity entity);

        // шаблон объявления: добавить компонент типа T к сущности по ее id
        template <typename T, typename... Args>
        T& AddComponent(uint32_t id, Args&&... args);

        // шаблон объявления: получить ссылку на компонент типа T у сущности
        template <typename T>
        T& GetComponent(uint32_t id);

        // шаблон объявления: проверить, есть ли у сущности компонент типа T
        template <typename T>
        bool HasComponent(uint32_t id) const;

        // шаблон объявления: удалить компонент типа T у сущности
        template <typename T>
        void RemoveComponent(uint32_t id);

        // шаблон объявления: перебрать все сущности, у которых есть компонент типа T, и вызвать для них функцию func
        template <typename T>
        void Each(const std::function<void(uint32_t, T&)>& func);

        // обновляет скрипты и шаг физики на сцене за время кадра dt
        void OnUpdate(float dt, PhysicsWorld& physics);
        // рисует все спрайты сцены через пакетный рендерер с учетом камеры
        void OnRender(const Camera2D& camera);


        // id существующих сущностей на сцене по возрастанию
        const std::set<uint32_t>& GetEntities() const { return m_Entities; } 
        size_t GetEntityCount() const { return m_Entities.size(); }






    private:
        // общий базовый интерфейс для таблиц компонентов разных типов
        // чтобы хранить указатели на все таблицы в одном словаре m_Arrays
        struct IComponentArray {
            virtual ~IComponentArray() = default;
            // виртуальный метод позволяет удалить сущность по id из любой таблицы, даже не зная точный тип T
            virtual void Remove(uint32_t id) = 0;
        };

        // конкретная шаблонная таблица для одного типа компонента T (словарь: id сущности -> сам компонент T)
        template <typename T>
        struct ComponentArray : IComponentArray {
            std::unordered_map<uint32_t, T> Data;
            void Remove(uint32_t id) override { Data.erase(id); }
        };

        // находит таблицу компонентов для типа T, а если такой таблицы еще нет, сразу создает ее
        template <typename T>
        ComponentArray<T>& GetOrCreateArray() {
            // typeid(T) дает уникальный ключ типа компонента во время работы программы
            auto idx = std::type_index(typeid(T));
            auto it  = m_Arrays.find(idx);
            if (it == m_Arrays.end()) {
                auto arr = std::make_unique<ComponentArray<T>>();
                auto* raw = arr.get();
                m_Arrays[idx] = std::move(arr);
                return *raw;
            }
            // приводим базовый указатель IComponentArray обратно к нужному типу ComponentArray<T>
            return *static_cast<ComponentArray<T>*>(it->second.get());
        }

        // ищет таблицу компонентов для типа T только для чтения (не создает новую, если ее нет)
        template <typename T>
        const ComponentArray<T>* GetArrayPtr() const {
            auto idx = std::type_index(typeid(T));
            auto it  = m_Arrays.find(idx);
            if (it == m_Arrays.end()) return nullptr;
            return static_cast<const ComponentArray<T>*>(it->second.get());
        }

        uint32_t                m_NextID = 1; // счетчик для выдачи уникальных ID новым сущностям
        std::set<uint32_t>      m_Entities;   // отсортированный список всех живых ID на сцене
        // главное хранилище ECS: тип компонента -> таблица компонентов этого типа
        std::unordered_map<std::type_index, std::unique_ptr<IComponentArray>> m_Arrays;
    };





    
    // реализации шаблонных методов Scene 

    // создает компонент T из переданных аргументов (std::forward передает их без лишних копий) и кладет в таблицу по id
    template <typename T, typename... Args>
    T& Scene::AddComponent(uint32_t id, Args&&... args) {
        auto& arr = GetOrCreateArray<T>();
        arr.Data[id] = T{std::forward<Args>(args)...};
        return arr.Data[id];
    }

    // достает существующий компонент T по id сущности (метод at выбросит ошибку, если компонента нет)
    template <typename T>
    T& Scene::GetComponent(uint32_t id) {
        return GetOrCreateArray<T>().Data.at(id);
    }

    // безопасно проверяет наличие компонента T у сущности (вернет true или false)
    template <typename T>
    bool Scene::HasComponent(uint32_t id) const {
        auto* arr = GetArrayPtr<T>();
        return arr && arr->Data.count(id);
    }

    // стирает компонент T у конкретной сущности из таблицы
    template <typename T>
    void Scene::RemoveComponent(uint32_t id) {
        auto& arr = GetOrCreateArray<T>();
        arr.Data.erase(id);
    }

    // проходит циклом по всем записям таблицы типа T и вызывает переданную лямбда-функцию для каждой пары (id, компонент)
    template <typename T>
    void Scene::Each(const std::function<void(uint32_t, T&)>& func) {
        auto& arr = GetOrCreateArray<T>();
        for (auto& [id, comp] : arr.Data)
            func(id, comp);
    }

    // реализации шаблонных методов-оберток класса Entity (они просто вызывают те же методы у Scene, подставляя свой m_ID)

    // короткая запись entity.AddComponent<T>(...) вместо scene.AddComponent<T>(id, ...)
    template <typename T, typename... Args>
    T& Entity::AddComponent(Args&&... args) {
        return m_Scene->AddComponent<T>(m_ID, std::forward<Args>(args)...);
    }

    // короткая запись entity.GetComponent<T>()
    template <typename T>
    T& Entity::GetComponent() {
        return m_Scene->GetComponent<T>(m_ID);
    }

    // короткая запись entity.HasComponent<T>()
    template <typename T>
    bool Entity::HasComponent() const {
        return m_Scene->HasComponent<T>(m_ID);
    }

    // короткая запись entity.RemoveComponent<T>()
    template <typename T>
    void Entity::RemoveComponent() {
        m_Scene->RemoveComponent<T>(m_ID);
    }

} // namespace Engine
