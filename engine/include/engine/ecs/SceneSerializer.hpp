#pragma once

#include "engine/ecs/Scene.hpp"
#include <string>

namespace Engine {

    /// @brief Сохраняет и загружает данные Scene в/из JSON-файлов.
    ///
    /// Сериализует каждую сущность со всеми её компонентами:
    /// TagComponent, TransformComponent, SpriteComponent,
    /// RigidBodyComponent, CollectibleComponent.
    ///
    /// Физические тела НЕ сериализуются — они пересоздаются после загрузки
    /// в Scene::OnUpdate при обнаружении неинициализированных RigidBodyComponent.
    class SceneSerializer {
    public:
        SceneSerializer() = delete;

        /// Зарегистрировать именованную текстуру для сериализации
        static void RegisterTexture(const std::string& name, Texture2D* texture);
        static Texture2D* GetTexture(const std::string& name);
        static std::string GetTextureName(const Texture2D* texture);

        /// Сохранить всю сцену в JSON-файл.
        static bool Save(const Scene& scene, const std::string& filepath);

        /// Загрузить сцену из JSON-файла, заменив все текущие сущности.
        /// Возвращает true при успешной загрузке.
        static bool Load(Scene& scene, const std::string& filepath);
    };

} // namespace Engine
