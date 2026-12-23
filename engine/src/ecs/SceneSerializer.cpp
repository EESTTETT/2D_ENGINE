#include "engine/ecs/SceneSerializer.hpp"
#include "engine/ecs/GameSystems.hpp"
#include "engine/core/Logger.hpp"

#include <nlohmann/json.hpp>
#include <fstream>
#include <unordered_map>

using json = nlohmann::json;

namespace Engine {

    // двусторонний реестр текстур: чтобы при сохранении узнать имя текстуры по указателю, а при загрузке наоборот
    static std::unordered_map<std::string, Texture2D*> s_NameToTexture;
    static std::unordered_map<const Texture2D*, std::string> s_TextureToName;

    void SceneSerializer::RegisterTexture(const std::string& name, Texture2D* texture) {
        if (!texture) return;
        s_NameToTexture[name] = texture;
        s_TextureToName[texture] = name;
    }

    Texture2D* SceneSerializer::GetTexture(const std::string& name) {
        auto it = s_NameToTexture.find(name);
        return it != s_NameToTexture.end() ? it->second : nullptr;
    }

    std::string SceneSerializer::GetTextureName(const Texture2D* texture) {
        if (!texture) return "";
        auto it = s_TextureToName.find(texture);
        return it != s_TextureToName.end() ? it->second : "";
    }

    // перевод математических векторов glm в JSON-массивы [x, y] и обратно
    static json Vec2ToJson(const glm::vec2& v) {
        return json::array({v.x, v.y});
    }
    static glm::vec2 JsonToVec2(const json& j) {
        return {j[0].get<float>(), j[1].get<float>()};
    }
    static json Vec4ToJson(const glm::vec4& v) {
        return json::array({v.x, v.y, v.z, v.w});
    }
    static glm::vec4 JsonToVec4(const json& j) {
        return {j[0].get<float>(), j[1].get<float>(),
                j[2].get<float>(), j[3].get<float>()};
    }



    // обходит все сущности сцены, собирает их компоненты в JSON-объект и записывает в файл
    bool SceneSerializer::Save(const Scene& scene, const std::string& filepath) {
        json root;
        root["version"] = 1;
        root["entities"] = json::array();

        for (uint32_t id : scene.GetEntities()) {
            json entity;
            entity["id"] = id;

            // сохраняем имя сущности
            std::string entityName = "Entity";
            if (scene.HasComponent<TagComponent>(id)) {
                auto& tag = const_cast<Scene&>(scene).GetComponent<TagComponent>(id);
                entityName = tag.Name;
                entity["tag"] = {{"name", tag.Name}};
            }

            // сохраняем позицию, поворот и масштаб
            if (scene.HasComponent<TransformComponent>(id)) {
                auto& tc = const_cast<Scene&>(scene).GetComponent<TransformComponent>(id);
                entity["transform"] = {
                    {"position", Vec2ToJson(tc.Position)},
                    {"rotation", tc.Rotation},
                    {"scale",    Vec2ToJson(tc.Scale)}
                };
            }

            // сохраняем цвет спрайта и строковое имя его текстуры
            if (scene.HasComponent<SpriteComponent>(id)) {
                auto& sc = const_cast<Scene&>(scene).GetComponent<SpriteComponent>(id);
                std::string texName = GetTextureName(sc.Texture);
                if (texName.empty()) {
                    if (entityName.find("Coin") != std::string::npos || scene.HasComponent<CollectibleComponent>(id))
                        texName = "coin";
                    else if (entityName.find("Crate") != std::string::npos)
                        texName = "crate";
                }
                entity["sprite"] = {
                    {"color", Vec4ToJson(sc.Color)},
                    {"texture", texName},
                    {"hasTexture", sc.Texture != nullptr || !texName.empty()}
                };
            }

            // сохраняем настройки монетки
            if (scene.HasComponent<CollectibleComponent>(id)) {
                auto& cc = const_cast<Scene&>(scene).GetComponent<CollectibleComponent>(id);
                entity["collectible"] = {
                    {"scoreValue", cc.ScoreValue},
                    {"bobSpeed",   cc.BobSpeed},
                    {"bobAmount",  cc.BobAmount},
                    {"baseY",      cc.BaseY}
                };
            }

            // отмечаем наличие скрипта управления игроком
            if (entityName == "Player" || scene.HasComponent<NativeScriptComponent>(id)) {
                entity["script"] = {{"type", "PlayerController"}};
            }

            // сохраняем параметры физического тела
            if (scene.HasComponent<RigidBodyComponent>(id)) {
                auto& rb = const_cast<Scene&>(scene).GetComponent<RigidBodyComponent>(id);
                entity["rigidbody"] = {
                    {"type",     static_cast<int>(rb.Type)},
                    {"halfSize", Vec2ToJson(rb.HalfSize)},
                    {"density",  rb.Density},
                    {"friction", rb.Friction}
                };
            }

            root["entities"].push_back(entity);
        }

        std::ofstream out(filepath);
        if (!out.is_open()) {
            LOG_ERROR("SceneSerializer: Cannot open file for writing: %s", filepath.c_str());
            return false;
        }
        // dump(2) красиво форматирует JSON с отступами в 2 пробела
        out << root.dump(2);
        out.close();

        LOG_INFO("Scene saved to: %s (%zu entities)", filepath.c_str(), scene.GetEntityCount());
        return true;
    }



    // читает JSON файл, удаляет старые объекты со сцены и заново создает все сущности и компоненты
    bool SceneSerializer::Load(Scene& scene, const std::string& filepath) {
        std::ifstream in(filepath);
        if (!in.is_open()) {
            LOG_ERROR("SceneSerializer: Cannot open file: %s", filepath.c_str());
            return false;
        }

        json root;
        try {
            in >> root;
        } catch (const json::exception& e) {
            LOG_ERROR("SceneSerializer: JSON parse error: %s", e.what());
            return false;
        }
        in.close();

        // копируем множество ID перед удалением, чтобы не менять контейнер во время итерации по нему
        auto entityIds = scene.GetEntities();
        for (uint32_t id : entityIds)
            scene.DestroyEntity(Entity(id, &scene));

        // по очереди восстанавливаем каждую сущность из массива entities
        for (auto& jEntity : root["entities"]) {
            if (jEntity.contains("tilemap") && !jEntity.contains("sprite")) continue;

            std::string name = "Entity";
            if (jEntity.contains("tag") && jEntity["tag"].contains("name"))
                name = jEntity["tag"]["name"].get<std::string>();

            Entity entity = scene.CreateEntity(name);

            // восстанавливаем трансформацию
            if (jEntity.contains("transform")) {
                auto& tc = entity.GetComponent<TransformComponent>();
                auto& jt = jEntity["transform"];
                if (jt.contains("position")) tc.Position = JsonToVec2(jt["position"]);
                if (jt.contains("rotation")) tc.Rotation = jt["rotation"].get<float>();
                if (jt.contains("scale"))    tc.Scale    = JsonToVec2(jt["scale"]);
            }

            // восстанавливаем спрайт и находим указатель на загруженную текстуру по ее имени
            if (jEntity.contains("sprite")) {
                auto& js = jEntity["sprite"];
                SpriteComponent sc;
                if (js.contains("color")) sc.Color = JsonToVec4(js["color"]);
                std::string texName = "";
                if (js.contains("texture")) texName = js["texture"].get<std::string>();
                if (texName.empty()) {
                    if (name.find("Coin") != std::string::npos) texName = "coin";
                    else if (name.find("Crate") != std::string::npos) texName = "crate";
                }
                sc.Texture = GetTexture(texName);
                entity.AddComponent<SpriteComponent>(sc);
            }

            // восстанавливаем компонент собираемой монеты
            if (jEntity.contains("collectible") || name.find("Coin") != std::string::npos) {
                CollectibleComponent cc;
                if (jEntity.contains("collectible")) {
                    auto& jc = jEntity["collectible"];
                    if (jc.contains("scoreValue")) cc.ScoreValue = jc["scoreValue"].get<int>();
                    if (jc.contains("bobSpeed"))   cc.BobSpeed   = jc["bobSpeed"].get<float>();
                    if (jc.contains("bobAmount"))  cc.BobAmount  = jc["bobAmount"].get<float>();
                    if (jc.contains("baseY"))      cc.BaseY      = jc["baseY"].get<float>();
                    if (jc.contains("timer"))      cc.Timer      = jc["timer"].get<float>();
                }
                if (entity.HasComponent<TransformComponent>() && cc.BaseY == 0.0f) {
                    cc.BaseY = entity.GetComponent<TransformComponent>().Position.y;
                }
                entity.AddComponent<CollectibleComponent>(cc);
            }

            // восстанавливаем описание физического тела (Initialized = false заставит Scene::OnUpdate создать его в Box2D)
            if (jEntity.contains("rigidbody")) {
                auto& jr = jEntity["rigidbody"];
                RigidBodyComponent rb;
                if (jr.contains("type"))     rb.Type     = static_cast<BodyType>(jr["type"].get<int>());
                if (jr.contains("halfSize")) rb.HalfSize = JsonToVec2(jr["halfSize"]);
                if (jr.contains("density"))  rb.Density  = jr["density"].get<float>();
                if (jr.contains("friction")) rb.Friction = jr["friction"].get<float>();
                rb.Initialized = false;
                entity.AddComponent<RigidBodyComponent>(rb);
            }
        }

        LOG_INFO("Scene loaded from: %s (%zu entities)", filepath.c_str(), scene.GetEntityCount());
        return true;
    }

} // namespace Engine
