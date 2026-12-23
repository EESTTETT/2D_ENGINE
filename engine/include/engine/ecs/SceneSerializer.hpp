#pragma once

#include "engine/ecs/Scene.hpp"
#include <string>

namespace Engine {

    // сохраняет все сущности и компоненты сцены в JSON файл и загружает их обратно
    // сами тела Box2D в файл не пишутся, автоматически создаются заново при первом кадре физики
    class SceneSerializer {
    public:
        SceneSerializer() = delete;

        // связывает строковое имя текстуры (например "coin") с указателем на Texture2D для записи в JSON
        static void RegisterTexture(const std::string& name, Texture2D* texture);
        static Texture2D* GetTexture(const std::string& name);
        static std::string GetTextureName(const Texture2D* texture);

        // записывает текущую сцену на диск в формате JSON
        static bool Save(const Scene& scene, const std::string& filepath);

        // очищает текущую сцену и восстанавливает все сущности из JSON-файла
        static bool Load(Scene& scene, const std::string& filepath);
    };

}
