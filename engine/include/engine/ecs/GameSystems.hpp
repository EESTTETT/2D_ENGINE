#pragma once

#include "engine/ecs/Scene.hpp"
#include "engine/physics/PhysicsWorld.hpp"
#include "engine/audio/AudioManager.hpp"

#include <glm/glm.hpp>
#include <functional>
#include <string>

namespace Engine {

    /// @brief Помечает сущность как собираемый предмет (монета, кристалл и т. д.).
    struct CollectibleComponent {
        int   ScoreValue = 10;
        float BobSpeed   = 3.0f;    // скорость вертикального покачивания
        float BobAmount  = 0.15f;   // амплитуда вертикального покачивания
        float Timer      = 0.0f;
        float BaseY      = 0.0f;    // исходная координата Y
        bool  Collected  = false;
    };

    /// @brief Отслеживает состояние игры: счёт, монеты, победа/поражение.
    struct GameState {
        int   Score       = 0;
        int   TotalCoins  = 0;
        int   Collected   = 0;
        bool  GameOver    = false;
        bool  Won         = false;
        float GameTime    = 0.0f;

        void Reset() {
            Score = 0; Collected = 0;
            GameOver = false; Won = false; GameTime = 0.0f;
        }
    };

    /// @brief Игровые системы: анимация монет, проверка подбора, подсчёт очков.
    class GameSystems {
    public:
        /// Анимация собираемых предметов (покачивание вверх/вниз и вращение).
        static void UpdateCollectibles(Scene& scene, float dt) {
            scene.Each<CollectibleComponent>([&](uint32_t id, CollectibleComponent& cc) {
                if (cc.Collected) return;
                if (!scene.HasComponent<TransformComponent>(id)) return;

                cc.Timer += dt;
                auto& tc = scene.GetComponent<TransformComponent>(id);
                tc.Position.y = cc.BaseY + std::sin(cc.Timer * cc.BobSpeed) * cc.BobAmount;

                // Вращение монеты
                tc.Rotation += 90.0f * dt;
            });
        }

        /// Проверить, достаточно ли близко игрок для подбора монет.
        static void CheckCollection(Scene& scene, uint32_t playerId,
                                     GameState& state, AudioManager* audio = nullptr) {
            if (!scene.HasComponent<TransformComponent>(playerId)) return;
            auto& playerTC = scene.GetComponent<TransformComponent>(playerId);

            scene.Each<CollectibleComponent>([&](uint32_t id, CollectibleComponent& cc) {
                if (cc.Collected) return;
                if (!scene.HasComponent<TransformComponent>(id)) return;
                auto& coinTC = scene.GetComponent<TransformComponent>(id);

                float dist = glm::length(playerTC.Position - coinTC.Position);
                if (dist < 0.8f) {
                    cc.Collected = true;
                    state.Score += cc.ScoreValue;
                    state.Collected++;

                    // Скрыть монету
                    if (scene.HasComponent<SpriteComponent>(id)) {
                        scene.GetComponent<SpriteComponent>(id).Color.a = 0.0f;
                    }

                    // Воспроизвести звук подбора
                    if (audio) audio->PlaySound("collect");

                    // Проверить условие победы
                    if (state.Collected >= state.TotalCoins) {
                        state.Won = true;
                        state.GameOver = true;
                    }
                }
            });
        }

        /// Подсчитать общее количество несобранных предметов на сцене.
        static int CountCollectibles(Scene& scene) {
            int count = 0;
            scene.Each<CollectibleComponent>([&](uint32_t, CollectibleComponent& cc) {
                if (!cc.Collected) count++;
            });
            return count;
        }
    };

} // namespace Engine
