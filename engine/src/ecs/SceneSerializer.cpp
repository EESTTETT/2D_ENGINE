#include "engine/ecs/SceneSerializer.hpp"
#include "engine/core/Logger.hpp"

#include <nlohmann/json.hpp>
#include <fstream>

using json = nlohmann::json;

namespace Engine {

    // ── Helpers ─────────────────────────────────────────────────────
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

    // ── Save ────────────────────────────────────────────────────────
    bool SceneSerializer::Save(const Scene& scene, const std::string& filepath) {
        json root;
        root["version"] = 1;
        root["entities"] = json::array();

        for (uint32_t id : scene.GetEntities()) {
            json entity;
            entity["id"] = id;

            // Tag
            if (scene.HasComponent<TagComponent>(id)) {
                auto& tag = const_cast<Scene&>(scene).GetComponent<TagComponent>(id);
                entity["tag"] = {{"name", tag.Name}};
            }

            // Transform
            if (scene.HasComponent<TransformComponent>(id)) {
                auto& tc = const_cast<Scene&>(scene).GetComponent<TransformComponent>(id);
                entity["transform"] = {
                    {"position", Vec2ToJson(tc.Position)},
                    {"rotation", tc.Rotation},
                    {"scale",    Vec2ToJson(tc.Scale)}
                };
            }

            // Sprite
            if (scene.HasComponent<SpriteComponent>(id)) {
                auto& sc = const_cast<Scene&>(scene).GetComponent<SpriteComponent>(id);
                entity["sprite"] = {
                    {"color", Vec4ToJson(sc.Color)},
                    {"hasTexture", sc.Texture != nullptr}
                    // Note: texture path is not stored (would need a resource manager)
                };
            }

            // RigidBody
            if (scene.HasComponent<RigidBodyComponent>(id)) {
                auto& rb = const_cast<Scene&>(scene).GetComponent<RigidBodyComponent>(id);
                entity["rigidbody"] = {
                    {"type",     static_cast<int>(rb.Type)},
                    {"halfSize", Vec2ToJson(rb.HalfSize)},
                    {"density",  rb.Density},
                    {"friction", rb.Friction}
                };
            }

            // Tilemap
            if (scene.HasComponent<TilemapComponent>(id)) {
                auto& tm = const_cast<Scene&>(scene).GetComponent<TilemapComponent>(id);
                entity["tilemap"] = {
                    {"width",     tm.MapWidth},
                    {"height",    tm.MapHeight},
                    {"tileSize",  tm.TileSize},
                    {"cellPixel", Vec2ToJson(tm.CellPixelSize)},
                    {"columns",   tm.TilesetColumns},
                    {"tiles",     tm.Tiles}
                };
            }

            root["entities"].push_back(entity);
        }

        std::ofstream out(filepath);
        if (!out.is_open()) {
            LOG_ERROR("SceneSerializer: Cannot open file for writing: %s", filepath.c_str());
            return false;
        }
        out << root.dump(2);
        out.close();

        LOG_INFO("Scene saved to: %s (%zu entities)", filepath.c_str(), scene.GetEntityCount());
        return true;
    }

    // ── Load ────────────────────────────────────────────────────────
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

        // Clear existing scene
        auto entityIds = scene.GetEntities(); // copy
        for (uint32_t id : entityIds)
            scene.DestroyEntity(Entity(id, &scene));

        // Load entities
        for (auto& jEntity : root["entities"]) {
            std::string name = "Entity";
            if (jEntity.contains("tag") && jEntity["tag"].contains("name"))
                name = jEntity["tag"]["name"].get<std::string>();

            Entity entity = scene.CreateEntity(name);

            // Transform
            if (jEntity.contains("transform")) {
                auto& tc = entity.GetComponent<TransformComponent>();
                auto& jt = jEntity["transform"];
                if (jt.contains("position")) tc.Position = JsonToVec2(jt["position"]);
                if (jt.contains("rotation")) tc.Rotation = jt["rotation"].get<float>();
                if (jt.contains("scale"))    tc.Scale    = JsonToVec2(jt["scale"]);
            }

            // Sprite
            if (jEntity.contains("sprite")) {
                auto& js = jEntity["sprite"];
                SpriteComponent sc;
                if (js.contains("color")) sc.Color = JsonToVec4(js["color"]);
                entity.AddComponent<SpriteComponent>(sc);
            }

            // RigidBody
            if (jEntity.contains("rigidbody")) {
                auto& jr = jEntity["rigidbody"];
                RigidBodyComponent rb;
                if (jr.contains("type"))     rb.Type     = static_cast<BodyType>(jr["type"].get<int>());
                if (jr.contains("halfSize")) rb.HalfSize = JsonToVec2(jr["halfSize"]);
                if (jr.contains("density"))  rb.Density  = jr["density"].get<float>();
                if (jr.contains("friction")) rb.Friction = jr["friction"].get<float>();
                rb.Initialized = false; // physics will re-create the body
                entity.AddComponent<RigidBodyComponent>(rb);
            }

            // Tilemap
            if (jEntity.contains("tilemap")) {
                auto& jm = jEntity["tilemap"];
                TilemapComponent tm;
                if (jm.contains("width"))     tm.MapWidth        = jm["width"].get<int>();
                if (jm.contains("height"))    tm.MapHeight       = jm["height"].get<int>();
                if (jm.contains("tileSize"))  tm.TileSize        = jm["tileSize"].get<float>();
                if (jm.contains("cellPixel")) tm.CellPixelSize   = JsonToVec2(jm["cellPixel"]);
                if (jm.contains("columns"))   tm.TilesetColumns  = jm["columns"].get<int>();
                if (jm.contains("tiles"))     tm.Tiles = jm["tiles"].get<std::vector<int>>();
                entity.AddComponent<TilemapComponent>(tm);
            }
        }

        LOG_INFO("Scene loaded from: %s (%zu entities)", filepath.c_str(), scene.GetEntityCount());
        return true;
    }

} // namespace Engine
