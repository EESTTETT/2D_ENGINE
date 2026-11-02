#pragma once

#include "engine/ecs/Scene.hpp"
#include <string>

namespace Engine {

    /// @brief Saves and loads Scene data to/from JSON files.
    ///
    /// Serialises every entity with its components:
    /// TagComponent, TransformComponent, SpriteComponent,
    /// RigidBodyComponent, TilemapComponent.
    ///
    /// Physics bodies are NOT serialised — they are re-created on load
    /// by Scene::OnUpdate when it encounters uninitialised RigidBodyComponents.
    class SceneSerializer {
    public:
        SceneSerializer() = delete;

        /// Save the entire scene to a JSON file.
        static bool Save(const Scene& scene, const std::string& filepath);

        /// Load a scene from a JSON file, replacing all existing entities.
        /// Returns true on success.
        static bool Load(Scene& scene, const std::string& filepath);
    };

} // namespace Engine
