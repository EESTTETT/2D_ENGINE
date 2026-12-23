#pragma once

#include "engine/ecs/Scene.hpp"
#include "engine/physics/PhysicsWorld.hpp"
#include "engine/audio/AudioManager.hpp"

#include <glm/glm.hpp>
#include <functional>
#include <string>

namespace Engine {

    // компонент монетки
    struct CollectibleComponent {
        int   ScoreValue = 10;      // сколько очков дает монета
        float BobSpeed   = 3.0f;    // частота плавного покачивания вверх-вниз
        float BobAmount  = 0.15f;   // высота покачивания относительно центра
        float Timer      = 0.0f;    // накопитель времени для синусоиды
        float BaseY      = 0.0f;    // начальная высота Y, вркруг которой качается монета
        bool  Collected  = false;   // подобрана ли уже эта монета
    };



    // текущее состояние игровой сессии (очки, счетчик монет, таймер и флаги победы/проигрыша)
    struct GameState {
        int   Score       = 0;
        int   TotalCoins  = 0;
        int   Collected   = 0;
        bool  GameOver    = false;
        bool  Won         = false;
        float GameTime    = 0.0f;

        // обнуляет прогресс перед новым запуском уровня
        void Reset() {
            Score = 0; Collected = 0;
            GameOver = false; Won = false; GameTime = 0.0f;
        }
    };

    

    // игровые системы для анимации и сбора монет
    class GameSystems {
    public:
        // каждый кадр покачивает несобранные монеты по синусоиде и вращает их
        static void UpdateCollectibles(Scene& scene, float dt) {
            scene.Each<CollectibleComponent>([&](uint32_t id, CollectibleComponent& cc) {
                if (cc.Collected) return;
                if (!scene.HasComponent<TransformComponent>(id)) return;

                cc.Timer += dt;
                auto& tc = scene.GetComponent<TransformComponent>(id);
                tc.Position.y = cc.BaseY + std::sin(cc.Timer * cc.BobSpeed) * cc.BobAmount;

                // плавное вращение монеты со скоростью 90 градусов в секунду
                tc.Rotation += 90.0f * dt;
            });
        }

        // проверяет расстояние от игрока до каждой монеты и засчитывает подбор
        static void CheckCollection(Scene& scene, uint32_t playerId,
                                     GameState& state, AudioManager* audio = nullptr) {
            if (!scene.HasComponent<TransformComponent>(playerId)) return;
            auto& playerTC = scene.GetComponent<TransformComponent>(playerId);

            scene.Each<CollectibleComponent>([&](uint32_t id, CollectibleComponent& cc) {
                if (cc.Collected) return;
                if (!scene.HasComponent<TransformComponent>(id)) return;
                auto& coinTC = scene.GetComponent<TransformComponent>(id);

                // glm::length считает длину вектора разности, то есть расстояние между центрами
                float dist = glm::length(playerTC.Position - coinTC.Position);
                if (dist < 0.8f) {
                    cc.Collected = true;
                    state.Score += cc.ScoreValue;
                    state.Collected++;

                    // делаем спрайт монеты полностью прозрачным (альфа = 0)
                    if (scene.HasComponent<SpriteComponent>(id)) {
                        scene.GetComponent<SpriteComponent>(id).Color.a = 0.0f;
                    }

                    // включаем звуковой эффект сбора монеты
                    if (audio) audio->PlaySound("collect");

                    // если собрали все монеты на карте, фиксируем победу
                    if (state.Collected >= state.TotalCoins) {
                        state.Won = true;
                        state.GameOver = true;
                    }
                }
            });
        }

        // считает количество всех активных монет на сцене
        static int CountCollectibles(Scene& scene) {
            int count = 0;
            scene.Each<CollectibleComponent>([&](uint32_t, CollectibleComponent& cc) {
                if (!cc.Collected) count++;
            });
            return count;
        }
    };

} // namespace Engine
