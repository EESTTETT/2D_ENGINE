#pragma once

#include "engine/ecs/Scene.hpp"
#include <string>

namespace Engine {

    /// @brief Saves and loads Scene data to/from JSON files.
    ///
    /// Serialises every entity with its components:
    /// TagComponent, TransformComponent, SpriteComponent,
    /// RigidBodyComponent, CollectibleComponent.
    ///
    /// Physics bodies are NOT serialised - they are re-created on load
    /// by Scene::OnUpdate when it encounters uninitialised RigidBodyComponents.
    class SceneSerializer {
    public:
        SceneSerializer() = delete;

        /// Register named texture assets for serialization
        static void RegisterTexture(const std::string& name, Texture2D* texture);
        static Texture2D* GetTexture(const std::string& name);
        static std::string GetTextureName(const Texture2D* texture);

        /// Save the entire scene to a JSON file.
        static bool Save(const Scene& scene, const std::string& filepath);

        /// Load a scene from a JSON file, replacing all existing entities.
        /// Returns true on success.
        static bool Load(Scene& scene, const std::string& filepath);
    };

} // namespace Engine
