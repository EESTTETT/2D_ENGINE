#include "engine/Engine.hpp"
#include "engine/editor/ImGuiLayer.hpp"
#include "engine/ecs/GameSystems.hpp"

#include <imgui.h>
#include <glad/gl.h>
#include <SFML/Window.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <deque>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

// Консоль редактора
static std::deque<std::string> g_Log;
static void Log(const std::string& msg) {
    g_Log.push_back(msg);
    if (g_Log.size() > 200) g_Log.pop_front();
}

// СКРИПТЫ ИГРОВЫХ ОБЪЕКТОВ

class PlayerController : public Engine::ScriptableEntity {
public:
    float                 MoveSpeed       = 8.0f;
    float                 JumpImpulse     = 12.8f;
    Engine::PhysicsWorld* Physics         = nullptr;
    Engine::AudioManager* Audio           = nullptr;
    bool*                 PanPausedFollow = nullptr;

private:
    bool  m_JumpPressedLastFrame = false;
    int   m_JumpsLeft            = 2;
    float m_CoyoteTimer          = 0.0f;

    bool CheckGrounded(b2BodyId bodyId, const glm::vec2& vel) {
        if (!Physics) return false;
        if (vel.y > 0.5f) return false; // Движение вверх в прыжке — персонаж не на земле

        b2WorldId worldId = Physics->GetWorldId();

        // 1. Проверка контактов Box2D (быстро и точно)
        int capacity = b2Body_GetContactCapacity(bodyId);
        if (capacity > 0) {
            std::vector<b2ContactData> contacts(capacity);
            int count = b2Body_GetContactData(bodyId, contacts.data(), capacity);
            for (int i = 0; i < count; ++i) {
                b2Vec2 normal = contacts[i].manifold.normal;
                b2BodyId bodyA = b2Shape_GetBody(contacts[i].shapeIdA);
                if (B2_ID_EQUALS(bodyA, bodyId)) {
                    if (normal.y < -0.3f) return true;
                } else {
                    if (normal.y > 0.3f) return true;
                }
            }
        }

        // 2. Трёхточечный луч вниз от ног (устойчив к стыкам и движущимся ящикам)
        b2Vec2 pos = b2Body_GetPosition(bodyId);
        b2QueryFilter filter = b2DefaultQueryFilter();
        float halfW = 0.40f;
        float startY = pos.y - 0.40f;
        float rayLen = 0.25f;

        float offsets[3] = {-halfW, 0.0f, halfW};
        for (float ox : offsets) {
            b2RayResult r = b2World_CastRayClosest(worldId, {pos.x + ox, startY}, {0.0f, -rayLen}, filter);
            if (B2_IS_NON_NULL(r.shapeId)) {
                b2BodyId hit = b2Shape_GetBody(r.shapeId);
                if (!B2_ID_EQUALS(hit, bodyId)) {
                    return true;
                }
            }
        }

        return false;
    }

public:
    void OnCreate() override { Log("[INFO] PlayerController ready with Double Jump."); }

    void OnUpdate(float dt) override {
        if (!Physics || !HasComponent<Engine::RigidBodyComponent>()) return;
        auto& rb = GetComponent<Engine::RigidBodyComponent>();
        if (!rb.Initialized) return;

        // Пропускаем движение игрока, если сейчас идёт ввод в текстовое поле ImGui
        if (Engine::ImGuiLayer::WantCaptureKeyboard()) return;

        // Поддержка и WASD, и клавиш-стрелок
        bool moveLeft  = Engine::Input::IsKeyPressed(sf::Keyboard::Key::A) || 
                         Engine::Input::IsKeyPressed(sf::Keyboard::Key::Left);
        bool moveRight = Engine::Input::IsKeyPressed(sf::Keyboard::Key::D) || 
                         Engine::Input::IsKeyPressed(sf::Keyboard::Key::Right);
        bool jumpKey   = Engine::Input::IsKeyPressed(sf::Keyboard::Key::Space) || 
                         Engine::Input::IsKeyPressed(sf::Keyboard::Key::W) || 
                         Engine::Input::IsKeyPressed(sf::Keyboard::Key::Up);

        if ((moveLeft || moveRight || jumpKey) && PanPausedFollow) {
            *PanPausedFollow = false;
        }

        glm::vec2 vel = Physics->GetLinearVelocity(rb.BodyId);
        if (moveLeft && !moveRight)      vel.x = -MoveSpeed;
        else if (moveRight && !moveLeft) vel.x =  MoveSpeed;
        else                             vel.x *= 0.85f;

        // Определение земли с учётом Coyote Time (задержки после схода с края)
        bool isGrounded = CheckGrounded(rb.BodyId, vel);
        if (isGrounded) {
            m_CoyoteTimer = 0.12f;
            m_JumpsLeft = 2; // Полный сброс прыжков при касании земли
        } else {
            if (m_CoyoteTimer > 0.0f) {
                m_CoyoteTimer -= dt;
            }
        }

        // Логика прыжка:
        if (jumpKey) {
            if (!m_JumpPressedLastFrame) {
                // Прыжок с земли
                if (isGrounded || m_CoyoteTimer > 0.0f) {
                    vel.y = JumpImpulse;
                    if (Audio) Audio->PlaySound("jump");
                    m_CoyoteTimer = 0.0f;
                    m_JumpsLeft = 1;
                }
                // Двойной прыжок в воздухе (78% импульса)
                else if (m_JumpsLeft > 0) {
                    vel.y = JumpImpulse * 0.78f;
                    if (Audio) Audio->PlaySound("jump");
                    m_JumpsLeft = 0;
                }
            }
            m_JumpPressedLastFrame = true;
        } else {
            m_JumpPressedLastFrame = false;
        }

        // Применяем линейную скорость к физическому телу
        Physics->SetLinearVelocity(rb.BodyId, vel);
    }
};

// Структуры и функции управления картами
struct MapFileInfo {
    std::string Name;        // например, "default", "Level_1"
    std::string Filename;    // например, "default.json", "Level_1.json"
    std::string FullPath;    // например, "assets/scenes/default.json"
    uintmax_t   FileSizeBytes = 0;
};

static std::string SanitizeMapName(std::string name) {
    while (!name.empty() && (name.front() == ' ' || name.front() == '\t')) name.erase(name.begin());
    while (!name.empty() && (name.back() == ' ' || name.back() == '\t')) name.pop_back();

    if (name.size() >= 5 && name.substr(name.size() - 5) == ".json") {
        name = name.substr(0, name.size() - 5);
    }

    for (char& c : name) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<'  || c == '>' || c == '|') {
            c = '_';
        }
    }
    if (name.empty()) name = "Untitled";
    return name;
}

static std::vector<MapFileInfo> ScanAvailableMaps() {
    std::vector<MapFileInfo> maps;
    namespace fs = std::filesystem;
    const std::string dir = "assets/scenes";
    if (!fs::exists(dir)) {
        fs::create_directories(dir);
    }
    for (const auto& entry : fs::directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        std::string filename = entry.path().filename().string();
        if (entry.path().extension() == ".json") {
            // Исключаем внутренний временный снимок активной игры
            if (filename == "active_run.json") continue;

            MapFileInfo info;
            info.Filename = filename;
            info.Name = entry.path().stem().string();
            info.FullPath = entry.path().string();
            try {
                info.FileSizeBytes = entry.file_size();
            } catch (...) {
                info.FileSizeBytes = 0;
            }
            maps.push_back(info);
        }
    }
    std::sort(maps.begin(), maps.end(), [](const MapFileInfo& a, const MapFileInfo& b) {
        return a.Name < b.Name;
    });
    return maps;
}

int main() {
    Engine::Logger::Init();
    Engine::WindowProps props;
    props.Title = "My2DEngine"; props.Width = 1440; props.Height = 900;
    Engine::Window window(props);
    Engine::Renderer2D::Init();
    Engine::ImGuiLayer::Init(window.GetNativeWindow());

    Engine::Framebuffer sceneFB(1280, 720);
    float camH=12.0f, aspect=1280.0f/720.0f;
    Engine::Camera2D camera(-camH*aspect, camH*aspect, -camH, camH);
    std::unique_ptr<Engine::PhysicsWorld> physics;
    Engine::Texture2D crateTex("assets/textures/crate.png");
    Engine::Texture2D coinTex("assets/textures/coin.png");
    Engine::SceneSerializer::RegisterTexture("crate", &crateTex);
    Engine::SceneSerializer::RegisterTexture("coin",  &coinTex);
    Engine::AudioManager audio;

    // Загрузка звуковых эффектов
    audio.LoadSound("jump",    "assets/audio/jump.wav");
    audio.LoadSound("collect", "assets/audio/collect.wav");

    Engine::Scene scene;
    Engine::GameState gameState;
    glm::vec3 cameraPos(0);
    float zoom=1.0f;
    bool isPlaying=false, editorMode=true;
    uint32_t selectedEntity=0, playerId=0;
    glm::vec4 bgColor={0.12f,0.12f,0.18f,1};

    // Красная рамка границ мира и оси координат
    bool showWorldBounds   = true;                     // Красная рамка мира
    bool showCoordAxes     = true;                     // Центральные оси (X=0, Y=0)
    glm::vec2 outerBoundsX = {-50.0f, 50.0f};          // От -50 до 50 по X
    glm::vec2 outerBoundsY = {-40.0f, 40.0f};          // От -40 до 40 по Y
    float frameThickness   = 0.35f;                    // Толщина линии в мировых единицах
    glm::vec4 outerFrameColor = {1.0f, 0.2f, 0.2f, 0.9f}; // Цвет красной рамки
    glm::vec4 axesColor       = {1.0f, 1.0f, 1.0f, 0.25f}; // Полупрозрачные белые оси

    // Состояние менеджера карт
    std::string currentMapFilePath = "";
    std::string currentMapName = "Demo Map (12 Coins)";
    std::string activeScenePath = "";

    bool showSaveAsModal = false;
    bool showRenameModal = false;
    bool showDeleteConfirmModal = false;
    bool showMapsManagerWindow = false;
    char mapNameInputBuf[128] = "MyNewMap";
    char renameMapInputBuf[128] = "";
    std::string mapTargetForAction = "";
    int selectedMapIndex = 0;

    // Состояние редактирования и выделения объектов
    bool isDraggingEntity      = false;
    bool isPanningCamera       = false;
    bool cameraFollowPlayer    = true;
    bool panPausedFollow       = false;
    glm::vec2 dragOffset       = {0.0f, 0.0f};
    bool snapToGrid            = false;
    float gridSize             = 0.5f;                  // Шаг привязки к сетке (0.5м или 1.0м)
    bool showSymmetryPreview   = true;                  // Показывать голубой силуэт симметрии в (-X, Y)
    glm::vec2 rmbSpawnWorldPos = {0.0f, 0.0f};          // Запомненная позиция мыши для контекстного меню

    // Загрузка сцены и настройка демо-уровня
    auto bindLoadedScene = [&]() {
        playerId = 0;
        for (uint32_t id : scene.GetEntities()) {
            if (scene.GetComponent<Engine::TagComponent>(id).Name == "Player") {
                playerId = id;
                if (!scene.HasComponent<Engine::NativeScriptComponent>(id)) {
                    scene.AddComponent<Engine::NativeScriptComponent>(id).Bind<PlayerController>();
                }
            }
        }
        gameState.Reset();
        gameState.TotalCoins = Engine::GameSystems::CountCollectibles(scene);
    };

    auto buildScene = [&]() {
        currentMapFilePath = "";
        currentMapName = "Demo Map (12 Coins)";
        physics = std::make_unique<Engine::PhysicsWorld>(glm::vec2{0.0f, -20.0f});
        Engine::SceneSerializer::Load(scene, "assets/demo_scene.json");
        bindLoadedScene();
        cameraPos = glm::vec3(0.0f, 6.0f, 0.0f);
        camera.SetPosition(cameraPos);
        panPausedFollow = false;
        Log("[INFO] Demo scene loaded: " + std::to_string(scene.GetEntityCount()) +
            " entities, " + std::to_string(gameState.TotalCoins) + " coins.");
    };

    buildScene();

    auto saveMapToFile = [&](const std::string& path) {
        namespace fs = std::filesystem;
        fs::path p(path);
        if (p.has_parent_path() && !fs::exists(p.parent_path())) {
            fs::create_directories(p.parent_path());
        }
        Engine::SceneSerializer::Save(scene, path);
        currentMapFilePath = path;
        currentMapName = p.stem().string();
        activeScenePath = path;
        Log("[INFO] Map saved to: " + path);
    };

    auto loadSceneFile = [&](const std::string& path) {
        physics = std::make_unique<Engine::PhysicsWorld>(glm::vec2{0.0f, -20.0f});
        Engine::SceneSerializer::Load(scene, path);
        bindLoadedScene();

        if (playerId != 0) {
            selectedEntity = playerId;
            if (scene.HasComponent<Engine::TransformComponent>(playerId)) {
                auto& ptc = scene.GetComponent<Engine::TransformComponent>(playerId);
                cameraPos = glm::vec3(ptc.Position.x, ptc.Position.y + 2.0f, 0.0f);
                camera.SetPosition(cameraPos);
            }
        }

        isPlaying = true;
        panPausedFollow = false;
        activeScenePath = path;
        if (std::filesystem::path(path).filename().string() != "active_run.json") {
            currentMapFilePath = path;
            currentMapName = std::filesystem::path(path).stem().string();
        }
        Log("[INFO] Map loaded: " + path + " (" + std::to_string(gameState.TotalCoins) + " coins)");
    };

    auto restartCurrentLevel = [&]() {
        if (!activeScenePath.empty() && std::filesystem::exists(activeScenePath)) {
            loadSceneFile(activeScenePath);
            Log("[INFO] Active scene restarted: " + activeScenePath);
        } else if (!currentMapFilePath.empty() && std::filesystem::exists(currentMapFilePath)) {
            loadSceneFile(currentMapFilePath);
            Log("[INFO] Map restarted: " + currentMapFilePath);
        } else {
            buildScene();
            Log("[INFO] Demo scene restarted.");
        }
    };

    auto centerCamera = [&](bool focusSelection = true) {
        if (focusSelection && selectedEntity != 0 && scene.GetEntities().count(selectedEntity) &&
            scene.HasComponent<Engine::TransformComponent>(selectedEntity)) {
            auto& tc = scene.GetComponent<Engine::TransformComponent>(selectedEntity);
            cameraPos = glm::vec3(tc.Position.x, tc.Position.y, 0.0f);
            panPausedFollow = (selectedEntity != playerId);
        } else {
            cameraPos = glm::vec3(0.0f, -4.0f, 0.0f);
            panPausedFollow = true;
        }
        camera.SetPosition(cameraPos);
    };

    auto enterStandaloneMode = [&]() {
        editorMode = false;
        Engine::SceneSerializer::Save(scene, "assets/scenes/active_run.json");
        activeScenePath = "assets/scenes/active_run.json";
        isPlaying = true;
        panPausedFollow = false;
        Log("[INFO] Standalone game mode");
    };

    auto rebuildRigidBody = [&](uint32_t id) {
        if (!physics || !scene.HasComponent<Engine::RigidBodyComponent>(id) ||
            !scene.HasComponent<Engine::TransformComponent>(id)) return;
        auto& rb = scene.GetComponent<Engine::RigidBodyComponent>(id);
        auto& tc = scene.GetComponent<Engine::TransformComponent>(id);
        if (rb.Initialized && b2Body_IsValid(rb.BodyId)) {
            b2DestroyBody(rb.BodyId);
        }
        bool lockRot = scene.HasComponent<Engine::NativeScriptComponent>(id);
        rb.BodyId = physics->CreateBody(
            rb.Type, tc.Position, rb.HalfSize, rb.Density, rb.Friction,
            glm::radians(tc.Rotation), lockRot);
        rb.Initialized = true;
    };

    // Вспомогательные функции создания и симметрии сущностей
    auto createPlatformAt = [&](glm::vec2 pos) -> uint32_t {
        auto e = scene.CreateEntity("Platform");
        e.GetComponent<Engine::TransformComponent>().Position = pos;
        e.GetComponent<Engine::TransformComponent>().Scale = {6.0f, 0.6f};
        e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{0.5f, 0.5f, 0.55f, 1.0f}});
        e.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
            Engine::BodyType::Static, {}, {3.0f, 0.3f}, 0.0f, 0.3f, false});
        rebuildRigidBody(e.GetID());
        selectedEntity = e.GetID();
        Log("[INFO] Created static platform.");
        return e.GetID();
    };

    auto createCrateAt = [&](glm::vec2 pos) -> uint32_t {
        auto e = scene.CreateEntity("Crate");
        e.GetComponent<Engine::TransformComponent>().Position = pos;
        e.GetComponent<Engine::TransformComponent>().Scale = {0.9f, 0.9f};
        e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{1.0f, 1.0f, 1.0f, 1.0f}, &crateTex});
        e.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
            Engine::BodyType::Dynamic, {}, {0.45f, 0.45f}, 0.5f, 0.4f, false});
        rebuildRigidBody(e.GetID());
        selectedEntity = e.GetID();
        Log("[INFO] Created wooden crate.");
        return e.GetID();
    };

    auto createCoinAt = [&](glm::vec2 pos) -> uint32_t {
        auto e = scene.CreateEntity("Coin");
        e.GetComponent<Engine::TransformComponent>().Position = pos;
        e.GetComponent<Engine::TransformComponent>().Scale = {0.8f, 0.8f};
        e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{1.0f, 1.0f, 1.0f, 1.0f}, &coinTex});
        auto& cc = e.AddComponent<Engine::CollectibleComponent>();
        cc.BaseY = pos.y;
        gameState.TotalCoins = Engine::GameSystems::CountCollectibles(scene);
        selectedEntity = e.GetID();
        Log("[INFO] Created collectible coin.");
        return e.GetID();
    };

    auto createSpriteAt = [&](glm::vec2 pos) -> uint32_t {
        auto e = scene.CreateEntity("New Sprite");
        e.GetComponent<Engine::TransformComponent>().Position = pos;
        e.GetComponent<Engine::TransformComponent>().Scale = {1.5f, 1.5f};
        e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{0.2f, 0.7f, 1.0f, 1.0f}});
        selectedEntity = e.GetID();
        Log("[INFO] Created sprite box.");
        return e.GetID();
    };

    auto deleteSelectedEntity = [&]() {
        if (selectedEntity != 0 && scene.GetEntities().count(selectedEntity)) {
            std::string name = scene.HasComponent<Engine::TagComponent>(selectedEntity)
                ? scene.GetComponent<Engine::TagComponent>(selectedEntity).Name : "Entity";
            if (selectedEntity == playerId) playerId = 0;
            scene.DestroyEntity(Engine::Entity(selectedEntity, &scene));
            gameState.TotalCoins = Engine::GameSystems::CountCollectibles(scene);
            selectedEntity = 0;
            Log("[INFO] Deleted entity: " + name);
        }
    };

    auto cloneEntityTo = [&](uint32_t srcId, glm::vec2 targetPos, const std::string& suffix) -> uint32_t {
        if (srcId == 0 || !scene.GetEntities().count(srcId) ||
            !scene.HasComponent<Engine::TransformComponent>(srcId)) return 0;

        std::string origTag = scene.HasComponent<Engine::TagComponent>(srcId)
            ? scene.GetComponent<Engine::TagComponent>(srcId).Name : "Entity";
        auto clone = scene.CreateEntity(origTag + suffix);
        auto& srcTc = scene.GetComponent<Engine::TransformComponent>(srcId);
        auto& cloneTc = clone.GetComponent<Engine::TransformComponent>();
        cloneTc.Position = targetPos;
        cloneTc.Scale    = srcTc.Scale;
        cloneTc.Rotation = srcTc.Rotation;

        if (scene.HasComponent<Engine::SpriteComponent>(srcId)) {
            auto& srcSp = scene.GetComponent<Engine::SpriteComponent>(srcId);
            clone.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{srcSp.Color, srcSp.Texture});
        }
        if (scene.HasComponent<Engine::RigidBodyComponent>(srcId)) {
            auto& srcRb = scene.GetComponent<Engine::RigidBodyComponent>(srcId);
            clone.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
                srcRb.Type, {}, srcRb.HalfSize, srcRb.Density, srcRb.Friction, false});
            rebuildRigidBody(clone.GetID());
        }
        if (scene.HasComponent<Engine::CollectibleComponent>(srcId)) {
            auto& srcCc = scene.GetComponent<Engine::CollectibleComponent>(srcId);
            auto& cloneCc = clone.AddComponent<Engine::CollectibleComponent>();
            cloneCc.ScoreValue = srcCc.ScoreValue;
            cloneCc.BaseY = cloneTc.Position.y;
            gameState.TotalCoins = Engine::GameSystems::CountCollectibles(scene);
        }
        selectedEntity = clone.GetID();
        Log("[INFO] Cloned '" + origTag + "' -> '" + origTag + suffix + "'");
        return clone.GetID();
    };

    auto duplicateEntity = [&](uint32_t srcId, glm::vec2 offset = {1.0f, 0.0f}) -> uint32_t {
        if (srcId == 0 || !scene.HasComponent<Engine::TransformComponent>(srcId)) return 0;
        return cloneEntityTo(srcId, scene.GetComponent<Engine::TransformComponent>(srcId).Position + offset, " (Copy)");
    };

    auto duplicateEntitySymmetrically = [&](uint32_t srcId, bool mirrorX, bool mirrorY) -> uint32_t {
        if (srcId == 0 || !scene.HasComponent<Engine::TransformComponent>(srcId)) return 0;
        auto pos = scene.GetComponent<Engine::TransformComponent>(srcId).Position;
        return cloneEntityTo(srcId, {mirrorX ? -pos.x : pos.x, mirrorY ? -pos.y : pos.y},
                             mirrorX ? " [Sym X]" : (mirrorY ? " [Sym Y]" : " [Copy]"));
    };

    auto lastTime = std::chrono::high_resolution_clock::now();

    // ГЛАВНЫЙ ИГРОВОЙ ЦИКЛ
    while (window.IsOpen()) {
        auto now = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        if (dt > 0.05f) dt = 0.05f;

        // Обработка событий окна
        while (const auto event = window.PollEvents()) {
            Engine::Input::ProcessEvent(*event);

            if (editorMode) Engine::ImGuiLayer::ProcessEvent(*event);
            if (event->is<sf::Event::Closed>()) window.Close();
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                // Esc: возврат в редактор из игры или снятие выделения/отмена перетаскивания в редакторе
                if (key->code == sf::Keyboard::Key::Escape) {
                    if (!editorMode) {
                        editorMode = true;
                        activeScenePath = currentMapFilePath;
                        Log("[INFO] Returned to Editor mode");
                    } else if (!Engine::ImGuiLayer::WantCaptureKeyboard()) {
                        selectedEntity = 0;
                        isDraggingEntity = false;
                    }
                }
                
                // F1 = переключение режима редактора / игры
                if (key->code == sf::Keyboard::Key::F1) {
                    if (editorMode) {
                        enterStandaloneMode();
                    } else {
                        editorMode = true;
                        activeScenePath = currentMapFilePath;
                        Log("[INFO] Editor mode ON");
                    }
                }
                
                // P = Пауза / продолжить (в редакторе и в игре)
                bool isP = (key->code == sf::Keyboard::Key::P || key->scancode == sf::Keyboard::Scan::P);
                if (isP && (!editorMode || !Engine::ImGuiLayer::WantCaptureKeyboard())) {
                    isPlaying = !isPlaying;
                    if (isPlaying) panPausedFollow = false;
                    Log(isPlaying ? "[INFO] Game Playing" : "[INFO] Game Paused");
                }
                
                // Ctrl+S = Сохранить сцену
                bool isS = (key->code == sf::Keyboard::Key::S || key->scancode == sf::Keyboard::Scan::S);
                if (isS && key->control) {
                    if (!currentMapFilePath.empty()) {
                        saveMapToFile(currentMapFilePath);
                    } else {
                        showSaveAsModal = true;
                        snprintf(mapNameInputBuf, sizeof(mapNameInputBuf), "%s", currentMapName.c_str());
                    }
                }
                
                // R = Перезапустить игру в любой момент
                bool isR = (key->code == sf::Keyboard::Key::R || key->scancode == sf::Keyboard::Scan::R);
                if (isR && (!editorMode || !Engine::ImGuiLayer::WantCaptureKeyboard())) {
                    restartCurrentLevel();
                }

                // Delete / Backspace = Удалить выделенную сущность в редакторе
                bool isDel = (key->code == sf::Keyboard::Key::Delete || key->code == sf::Keyboard::Key::Backspace);
                if (isDel && editorMode && !Engine::ImGuiLayer::WantCaptureKeyboard()) {
                    deleteSelectedEntity();
                }

                // Ctrl+D = Дублировать выделенную сущность
                bool isD = (key->code == sf::Keyboard::Key::D || key->scancode == sf::Keyboard::Scan::D);
                if (isD && key->control && editorMode && !Engine::ImGuiLayer::WantCaptureKeyboard()) {
                    if (selectedEntity != 0) {
                        duplicateEntity(selectedEntity, {1.0f, 0.0f});
                    }
                }

                // Ctrl+M = Отразить выделенную сущность по оси X
                bool isM = (key->code == sf::Keyboard::Key::M || key->scancode == sf::Keyboard::Scan::M);
                if (isM && key->control && editorMode && !Engine::ImGuiLayer::WantCaptureKeyboard()) {
                    if (selectedEntity != 0) {
                        duplicateEntitySymmetrically(selectedEntity, true, false);
                    }
                }
            }
            if (!editorMode || !Engine::ImGuiLayer::WantCaptureMouse()) {
                if (const auto* scroll = event->getIf<sf::Event::MouseWheelScrolled>()) {
                    zoom += scroll->delta * 0.1f;
                    zoom = std::max(0.2f, std::min(zoom, 4.0f));
                    camera.SetZoom(zoom);
                }
            }
        }

        // Зум с клавиатуры (Q = отдалить, E = приблизить)
        if (!editorMode || !Engine::ImGuiLayer::WantCaptureKeyboard()) {
            if (Engine::Input::IsKeyPressed(sf::Keyboard::Key::E)) {
                zoom = std::min(4.0f, zoom + 1.5f * dt);
                camera.SetZoom(zoom);
            }
            if (Engine::Input::IsKeyPressed(sf::Keyboard::Key::Q)) {
                zoom = std::max(0.2f, zoom - 1.5f * dt);
                camera.SetZoom(zoom);
            }
        }

        // Обновление логики и физики
        if (isPlaying && !gameState.GameOver) {
            gameState.GameTime += dt;

            // Настройка скриптов сущностей
            scene.Each<Engine::NativeScriptComponent>([&](uint32_t id, Engine::NativeScriptComponent& nsc){
                if (auto* pc = dynamic_cast<PlayerController*>(nsc.Instance)) {
                    pc->Physics = physics.get();
                    pc->Audio = &audio;
                    pc->PanPausedFollow = editorMode ? &panPausedFollow : nullptr;
                }
            });

            scene.OnUpdate(dt, *physics);
            Engine::GameSystems::UpdateCollectibles(scene, dt);
            Engine::GameSystems::CheckCollection(scene, playerId, gameState, &audio);

            // Условие победы: собраны все монеты
            if (gameState.TotalCoins > 0 && gameState.Collected >= gameState.TotalCoins && !gameState.GameOver) {
                gameState.GameOver = true;
                gameState.Won = true;
                Log("[INFO] Congratulations! You collected all coins and won! Press R to play again.");
            }

            // Проверка падения в пропасть: ниже нижней границы мира (красной рамки)
            if (playerId != 0 && scene.GetEntities().count(playerId) &&
                scene.HasComponent<Engine::TransformComponent>(playerId)) {
                auto& ptc = scene.GetComponent<Engine::TransformComponent>(playerId);
                if (ptc.Position.y < outerBoundsY.x) {
                    gameState.GameOver = true;
                    gameState.Won = false;
                    Log("[INFO] Player fell out of world bounds! Game Over. Press R to restart.");
                }
            }
        }

        // Плавное слежение камеры за игроком (в игре, при запуске и после переноса игрока во вьюпорте)
        bool shouldTrackPlayer = (!editorMode) ||
                                 (cameraFollowPlayer && !panPausedFollow && !isDraggingEntity && !isPanningCamera);
        if (shouldTrackPlayer && playerId != 0 && scene.GetEntities().count(playerId) &&
            scene.HasComponent<Engine::TransformComponent>(playerId)) {
            auto& ptc = scene.GetComponent<Engine::TransformComponent>(playerId);
            cameraPos.x += (ptc.Position.x - cameraPos.x) * 5.0f * dt;
            cameraPos.y += (ptc.Position.y - cameraPos.y) * 5.0f * dt;
            camera.SetPosition(cameraPos);
        }

        // Рендеринг сцены
        if (editorMode) {
            sceneFB.Bind();
        } else {
            auto sz = window.GetNativeWindow().getSize();
            if (sz.x > 0 && sz.y > 0) {
                glViewport(0, 0, (int)sz.x, (int)sz.y);
                float a = (float)sz.x / (float)sz.y;
                camera.SetProjection(-camH * a, camH * a, -camH, camH);
            }
        }

        glClearColor(bgColor.r, bgColor.g, bgColor.b, bgColor.a);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        Engine::Renderer2D::ResetStats();
        scene.OnRender(camera);

        // Красная рамка границ мира и оси координат
        if (showWorldBounds || showCoordAxes) {
            Engine::Renderer2D::BeginScene(camera);

            auto drawRectFrame = [&](const glm::vec2& minP, const glm::vec2& maxP, float thick, const glm::vec4& color) {
                float w = maxP.x - minP.x;
                float h = maxP.y - minP.y;
                float midX = (minP.x + maxP.x) * 0.5f;
                float midY = (minP.y + maxP.y) * 0.5f;

                // 4 стороны рамки
                Engine::Renderer2D::DrawQuad({midX, minP.y}, {w + thick, thick}, color);
                Engine::Renderer2D::DrawQuad({midX, maxP.y}, {w + thick, thick}, color);
                Engine::Renderer2D::DrawQuad({minP.x, midY}, {thick, h + thick}, color);
                Engine::Renderer2D::DrawQuad({maxP.x, midY}, {thick, h + thick}, color);

                // Угловые квадраты для ровных стыков рамки
                float cThick = thick * 2.0f;
                Engine::Renderer2D::DrawQuad({minP.x, minP.y}, {cThick, cThick}, color);
                Engine::Renderer2D::DrawQuad({maxP.x, minP.y}, {cThick, cThick}, color);
                Engine::Renderer2D::DrawQuad({minP.x, maxP.y}, {cThick, cThick}, color);
                Engine::Renderer2D::DrawQuad({maxP.x, maxP.y}, {cThick, cThick}, color);
            };

            // 1. Центральные оси (X = 0, Y = 0)
            if (showCoordAxes) {
                float axisThick = std::max(0.08f, frameThickness * 0.35f);
                float maxX = outerBoundsX.y;
                float minX = outerBoundsX.x;
                float maxY = outerBoundsY.y;
                float minY = outerBoundsY.x;
                // Горизонтальная ось (Y = 0)
                Engine::Renderer2D::DrawQuad({(minX + maxX) * 0.5f, 0.0f}, {maxX - minX, axisThick}, axesColor);
                // Вертикальная ось (X = 0)
                Engine::Renderer2D::DrawQuad({0.0f, (minY + maxY) * 0.5f}, {axisThick, maxY - minY}, axesColor);
                // Центр координат (0, 0)
                Engine::Renderer2D::DrawQuad({0.0f, 0.0f}, {axisThick * 3.5f, axisThick * 3.5f}, {1.0f, 1.0f, 0.2f, 0.9f});
            }

            // 2. Красная рамка мира (например, -50..50, -40..40)
            if (showWorldBounds) {
                drawRectFrame(
                    {outerBoundsX.x, outerBoundsY.x},
                    {outerBoundsX.y, outerBoundsY.y},
                    frameThickness,
                    outerFrameColor
                );
            }

            Engine::Renderer2D::EndScene();
        }

        if (editorMode) sceneFB.Unbind();

        auto stats = Engine::Renderer2D::GetStats();

        // HUD (всегда отображается в автономном игровом режиме)
        if (!editorMode) {
            Engine::ImGuiLayer::Begin();

            ImGui::SetNextWindowPos(ImVec2(14, 14));
            ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.07f, 0.08f, 0.11f, 0.82f));
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 10.0f));
            ImGui::Begin("##HUD", nullptr,
                ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize |
                ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing |
                ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoSavedSettings);
            ImGui::TextColored(ImVec4(0.45f, 0.82f, 1.0f, 1.0f), "MAP: %s", currentMapName.c_str());
            ImGui::Separator();
            ImGui::TextColored(ImVec4(1.0f, 0.88f, 0.25f, 1.0f), "COINS: %d / %d", gameState.Collected, gameState.TotalCoins);
            ImGui::Text("SCORE: %d   |   TIME: %.1fs", gameState.Score, gameState.GameTime);
            ImGui::Spacing();
            ImGui::TextDisabled("P: Pause  |  R: Restart  |  Q/E: Zoom  |  Esc/F1: Editor");
            ImGui::End();
            ImGui::PopStyleVar();
            ImGui::PopStyleColor();

            // Экран паузы в игровом режиме (по центру, увеличенный текст PAUSED)
            if (!isPlaying && !gameState.GameOver) {
                auto sz = window.GetNativeWindow().getSize();
                ImGui::SetNextWindowPos(ImVec2(sz.x * 0.5f, sz.y * 0.5f), 0, ImVec2(0.5f, 0.5f));
                ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(32.0f, 18.0f));
                ImGui::Begin("##PauseOverlay", nullptr,
                    ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|
                    ImGuiWindowFlags_NoMove|ImGuiWindowFlags_AlwaysAutoResize|
                    ImGuiWindowFlags_NoInputs|ImGuiWindowFlags_NoFocusOnAppearing|
                    ImGuiWindowFlags_NoBringToFrontOnFocus);
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.85f, 0.2f, 1.0f));
                ImGui::SetWindowFontScale(3.6f);
                ImGui::Text("PAUSED");
                ImGui::SetWindowFontScale(1.0f);
                ImGui::PopStyleColor();
                ImGui::End();
                ImGui::PopStyleVar();
            }

            // Экран окончания игры (Game Over)
            if (gameState.GameOver) {
                auto sz = window.GetNativeWindow().getSize();
                ImGui::SetNextWindowPos(ImVec2(sz.x*0.5f, sz.y*0.4f), 0, ImVec2(0.5f,0.5f));
                ImGui::Begin("##GameOver", nullptr,
                    ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|
                    ImGuiWindowFlags_NoMove|ImGuiWindowFlags_AlwaysAutoResize|
                    ImGuiWindowFlags_NoInputs|ImGuiWindowFlags_NoFocusOnAppearing|
                    ImGuiWindowFlags_NoBringToFrontOnFocus);
                ImGui::PushStyleColor(ImGuiCol_Text, gameState.Won ?
                    ImVec4(0.2f,1,0.2f,1) : ImVec4(1,0.3f,0.3f,1));
                ImGui::SetWindowFontScale(2.0f);
                ImGui::Text("%s", gameState.Won ? "YOU WIN!" : "GAME OVER");
                ImGui::SetWindowFontScale(1.0f);
                ImGui::PopStyleColor();
                ImGui::Text("Score: %d  Time: %.1fs", gameState.Score, gameState.GameTime);
                ImGui::Text("Press R to restart");
                ImGui::End();
            }

            Engine::ImGuiLayer::End();
        }

        // Интерфейс редактора (Editor UI)
        if (editorMode) {
            auto winSz = window.GetNativeWindow().getSize();
            glViewport(0,0,(int)winSz.x,(int)winSz.y);
            glClearColor(0.08f,0.08f,0.10f,1);
            glClear(GL_COLOR_BUFFER_BIT);

            Engine::ImGuiLayer::Begin();

            // Верхнее меню
            if (ImGui::BeginMainMenuBar()) {
                if (ImGui::BeginMenu("File")) {
                    if (ImGui::MenuItem("New Map (Clear Scene)")) {
                        auto ids = scene.GetEntities();
                        for (uint32_t id : ids) scene.DestroyEntity(Engine::Entity(id, &scene));
                        gameState.Reset();
                        physics = std::make_unique<Engine::PhysicsWorld>(glm::vec2{0.0f, -20.0f});
                        cameraPos = glm::vec3(0.0f, -4.0f, 0.0f);
                        camera.SetPosition(cameraPos);

                        auto g = scene.CreateEntity("Ground");
                        g.GetComponent<Engine::TransformComponent>().Position = {0.0f, -10.0f};
                        g.GetComponent<Engine::TransformComponent>().Scale = {40.0f, 2.0f};
                        g.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{0.3f, 0.65f, 0.3f, 1.0f}});
                        g.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
                            Engine::BodyType::Static, {}, {20.0f, 1.0f}, 0, 0.3f, false});

                        auto pl = scene.CreateEntity("Player");
                        pl.GetComponent<Engine::TransformComponent>().Position = {0.0f, -8.0f};
                        pl.GetComponent<Engine::TransformComponent>().Scale = {1.0f, 1.0f};
                        pl.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{1.0f, 0.85f, 0.1f, 1.0f}});
                        pl.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
                            Engine::BodyType::Dynamic, {}, {0.5f, 0.5f}, 1.0f, 0.5f, false});
                        pl.AddComponent<Engine::NativeScriptComponent>().Bind<PlayerController>();
                        playerId = pl.GetID();
                        selectedEntity = pl.GetID();
                        activeScenePath = "";
                        currentMapFilePath = "";
                        currentMapName = "Untitled";
                        isPlaying = false; // Ставим физику на паузу, чтобы редактор уровня открывался в спокойном режиме
                        Log("[INFO] New empty map created. Physics paused for editing (Press Play or P to simulate).");
                    }
                    ImGui::Separator();
                    if (ImGui::MenuItem("Save Map", "Ctrl+S")) {
                        if (!currentMapFilePath.empty()) {
                            saveMapToFile(currentMapFilePath);
                        } else {
                            showSaveAsModal = true;
                            snprintf(mapNameInputBuf, sizeof(mapNameInputBuf), "%s", currentMapName.c_str());
                        }
                    }
                    if (ImGui::MenuItem("Save Map As...")) {
                        showSaveAsModal = true;
                        snprintf(mapNameInputBuf, sizeof(mapNameInputBuf), "%s", currentMapName.c_str());
                    }

                    if (ImGui::BeginMenu("Load Map")) {
                        auto mapsList = ScanAvailableMaps();
                        if (mapsList.empty()) {
                            ImGui::TextDisabled("No maps found in assets/scenes/");
                        } else {
                            for (const auto& m : mapsList) {
                                bool isCur = (!currentMapFilePath.empty() && m.FullPath == currentMapFilePath);
                                std::string label = m.Name + (isCur ? "  [Active]" : "");
                                if (ImGui::MenuItem(label.c_str(), nullptr, isCur)) {
                                    loadSceneFile(m.FullPath);
                                }
                            }
                        }
                        ImGui::EndMenu();
                    }

                    if (ImGui::MenuItem("Maps Manager...")) {
                        showMapsManagerWindow = true;
                    }

                    ImGui::Separator();
                    if (ImGui::MenuItem("Reset to Demo Map (12 Coins)")) {
                        activeScenePath = "";
                        buildScene();
                        Log("[INFO] Reset to default demo map.");
                    }
                    ImGui::Separator();
                    if (ImGui::MenuItem("Exit")) window.Close();
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Entity")) {
                    if (ImGui::MenuItem("Create Platform")) {
                        createPlatformAt({cameraPos.x, cameraPos.y});
                    }
                    if (ImGui::MenuItem("Create Crate")) {
                        createCrateAt({cameraPos.x, cameraPos.y + 1.0f});
                    }
                    if (ImGui::MenuItem("Create Coin")) {
                        createCoinAt({cameraPos.x, cameraPos.y + 1.0f});
                    }
                    if (ImGui::MenuItem("Create Sprite (Box)")) {
                        createSpriteAt({cameraPos.x, cameraPos.y});
                    }
                    if (ImGui::MenuItem("Create Empty Entity")) {
                        selectedEntity = scene.CreateEntity("Empty Entity").GetID();
                        Log("[INFO] Created empty entity.");
                    }
                    ImGui::Separator();
                    if (selectedEntity != 0 && scene.GetEntities().count(selectedEntity)) {
                        if (ImGui::MenuItem("Duplicate Selected", "Ctrl+D")) {
                            duplicateEntity(selectedEntity, {1.0f, 0.0f});
                        }
                        if (ImGui::MenuItem("Mirror Selected across X", "Ctrl+M")) {
                            duplicateEntitySymmetrically(selectedEntity, true, false);
                        }
                        if (ImGui::MenuItem("Mirror Selected across Y")) {
                            duplicateEntitySymmetrically(selectedEntity, false, true);
                        }
                        ImGui::Separator();
                        if (ImGui::MenuItem("Delete Selected", "Del")) {
                            deleteSelectedEntity();
                        }
                    } else {
                        ImGui::TextDisabled("Select an entity for actions");
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Mode")) {
                    if (ImGui::MenuItem("Standalone Game (F1)")) {
                        enterStandaloneMode();
                    }
                    ImGui::Separator();
                    if (ImGui::MenuItem(isPlaying ? "Pause Physics (P)" : "Play Physics (P)")) {
                        isPlaying = !isPlaying;
                        if (isPlaying) panPausedFollow = false;
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("View")) {
                    if (ImGui::MenuItem("Center View on Scene (F)")) {
                        centerCamera(false);
                    }
                    if (ImGui::MenuItem("Track Player Camera", nullptr, &cameraFollowPlayer)) {
                        if (cameraFollowPlayer) panPausedFollow = false;
                    }
                    ImGui::EndMenu();
                }
                ImGui::EndMainMenuBar();
            }

            // Фиксированная раскладка редактора из 5 панелей
            const ImGuiViewport* mainVp = ImGui::GetMainViewport();
            ImVec2 workPos  = mainVp->WorkPos;
            ImVec2 workSize = mainVp->WorkSize;

            constexpr float pad = 4.0f;
            float availW3 = std::max(100.0f, workSize.x - pad * 4.0f);
            float availW2 = std::max(100.0f, workSize.x - pad * 3.0f);
            float availH  = std::max(100.0f, workSize.y - pad * 3.0f);

            float topH  = std::floor(availH * 0.60f);
            float botH  = availH - topH;

            float hierW = std::floor(availW3 * 0.203f);
            float ctrlW = std::floor(availW3 * 0.274f);
            float viewW = availW3 - hierW - ctrlW;

            float consW = std::floor(availW2 * 0.522f);
            float propW = availW2 - consW;

            float topY  = workPos.y + pad;
            float botY  = topY + topH + pad;

            const ImGuiWindowFlags staticWindowFlags =
                ImGuiWindowFlags_NoMove |
                ImGuiWindowFlags_NoResize |
                ImGuiWindowFlags_NoCollapse |
                ImGuiWindowFlags_NoDocking |
                ImGuiWindowFlags_NoSavedSettings;

            // Вьюпорт (верх-центр)
            ImGui::SetNextWindowPos(ImVec2(workPos.x + pad + hierW + pad, topY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(viewW, topH), ImGuiCond_Always);
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0,0));
            ImGui::Begin("Viewport", nullptr, staticWindowFlags);
            {
                // Панель инструментов в заголовке вьюпорта
                ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 4));
                ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6, 4));

                if (isPlaying) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.65f, 0.2f, 1.0f));
                    if (ImGui::Button("PLAYING (P)")) isPlaying = false;
                    ImGui::PopStyleColor();
                } else {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.45f, 0.1f, 1.0f));
                    if (ImGui::Button("BUILD MODE (P)")) {
                        isPlaying = true;
                        panPausedFollow = false;
                    }
                    ImGui::PopStyleColor();
                }

                ImGui::SameLine();
                if (snapToGrid) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.55f, 0.85f, 1.0f));
                    char snapLbl[32];
                    snprintf(snapLbl, sizeof(snapLbl), "Snap: %.1fm", gridSize);
                    if (ImGui::Button(snapLbl)) {
                        if (gridSize < 0.9f) gridSize = 1.0f;
                        else { snapToGrid = false; gridSize = 0.5f; }
                    }
                    ImGui::PopStyleColor();
                } else {
                    if (ImGui::Button("Snap: OFF")) {
                        snapToGrid = true;
                        gridSize = 0.5f;
                    }
                }

                ImGui::SameLine();
                if (showSymmetryPreview) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.6f, 0.75f, 1.0f));
                    if (ImGui::Button("Sym Ghost: ON")) showSymmetryPreview = false;
                    ImGui::PopStyleColor();
                } else {
                    if (ImGui::Button("Sym Ghost: OFF")) showSymmetryPreview = true;
                }

                ImGui::SameLine();
                if (ImGui::Button("Center (F)")) {
                    centerCamera(true);
                }

                ImGui::SameLine();
                if (cameraFollowPlayer) {
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.6f, 0.85f, 1.0f));
                    if (ImGui::Button("Track Cam: ON")) cameraFollowPlayer = false;
                    ImGui::PopStyleColor();
                } else {
                    if (ImGui::Button("Track Cam: OFF")) {
                        cameraFollowPlayer = true;
                        panPausedFollow = false;
                    }
                }

                if (selectedEntity != 0 && scene.GetEntities().count(selectedEntity)) {
                    ImGui::SameLine();
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.45f, 0.75f, 1.0f));
                    if (ImGui::Button("Mirror X")) {
                        duplicateEntitySymmetrically(selectedEntity, true, false);
                    }
                    ImGui::PopStyleColor();

                    ImGui::SameLine();
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.45f, 0.75f, 1.0f));
                    if (ImGui::Button("Mirror Y")) {
                        duplicateEntitySymmetrically(selectedEntity, false, true);
                    }
                    ImGui::PopStyleColor();

                    ImGui::SameLine();
                    if (ImGui::Button("Duplicate")) {
                        duplicateEntity(selectedEntity, {1.0f, 0.0f});
                    }

                    ImGui::SameLine();
                    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.2f, 0.2f, 1.0f));
                    if (ImGui::Button("Delete")) {
                        deleteSelectedEntity();
                    }
                    ImGui::PopStyleColor();
                }

                ImGui::PopStyleVar(2);
                ImGui::Separator();

                ImVec2 vp=ImGui::GetContentRegionAvail();
                if(vp.x>0&&vp.y>0){
                    if((int)vp.x!=sceneFB.GetWidth()||(int)vp.y!=sceneFB.GetHeight()){
                        sceneFB.Resize((int)vp.x,(int)vp.y);
                        float a=vp.x/vp.y;
                        camera.SetProjection(-camH*a,camH*a,-camH,camH);
                    }
                    // InvisibleButton перехватывает все события мыши (ЛКМ, ПКМ, СКМ) на холсте,
                    // чтобы Dear ImGui не воспринимал перетаскивание как перемещение окна Viewport.
                    ImGui::InvisibleButton("##ViewportCanvas", vp,
                        ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);

                    ImVec2 p0 = ImGui::GetItemRectMin();
                    ImVec2 p1 = ImGui::GetItemRectMax();
                    bool isHovered = ImGui::IsItemHovered();
                    bool isActive  = ImGui::IsItemActive();
                    ImVec2 mousePos = ImGui::GetMousePos();
                    ImDrawList* draw = ImGui::GetWindowDrawList();

                    // Вывод текстуры фреймбуфера сцены в область холста
                    draw->AddImage((ImTextureID)(uintptr_t)sceneFB.GetColorAttachmentID(),
                                   p0, p1, ImVec2(0,1), ImVec2(1,0));

                    auto worldToScreen = [&](const glm::vec2& wp) -> ImVec2 {
                        glm::mat4 vpMat = camera.GetViewProjectionMatrix();
                        glm::vec4 ndc = vpMat * glm::vec4(wp.x, wp.y, 0.0f, 1.0f);
                        float scrX = p0.x + ((ndc.x + 1.0f) * 0.5f) * (p1.x - p0.x);
                        float scrY = p0.y + ((1.0f - ndc.y) * 0.5f) * (p1.y - p0.y);
                        return ImVec2(scrX, scrY);
                    };

                    float normX = ((mousePos.x - p0.x) / (p1.x - p0.x)) * 2.0f - 1.0f;
                    float normY = 1.0f - ((mousePos.y - p0.y) / (p1.y - p0.y)) * 2.0f;
                    glm::mat4 invVP = glm::inverse(camera.GetViewProjectionMatrix());
                    glm::vec4 worldPos4 = invVP * glm::vec4(normX, normY, 0.0f, 1.0f);
                    glm::vec2 worldMouse = { worldPos4.x, worldPos4.y };

                    // Зум колёсиком мыши во вьюпорте
                    if (isHovered) {
                        float wheel = ImGui::GetIO().MouseWheel;
                        if (wheel != 0.0f) {
                            zoom = glm::clamp(zoom + wheel * 0.15f, 0.2f, 4.0f);
                            camera.SetZoom(zoom);
                        }
                    }

                    // Панорамирование камеры (ЛКМ по пустому фону, СКМ или Space/Alt + ЛКМ)
                    bool panWithSpace = (ImGui::IsKeyDown(ImGuiKey_Space) || ImGui::IsKeyDown(ImGuiKey_LeftAlt)) && ImGui::IsMouseDown(ImGuiMouseButton_Left);
                    bool panWithMmb   = ImGui::IsMouseDown(ImGuiMouseButton_Middle);
                    if (isActive && (panWithSpace || panWithMmb)) {
                        isPanningCamera = true;
                        isDraggingEntity = false;
                    }

                    if (isPanningCamera) {
                        if (ImGui::IsMouseDown(ImGuiMouseButton_Left) || ImGui::IsMouseDown(ImGuiMouseButton_Middle)) {
                            ImVec2 delta = ImGui::GetIO().MouseDelta;
                            if (delta.x != 0.0f || delta.y != 0.0f) {
                                panPausedFollow = true; // Удерживаем ручной сдвиг камеры, пока игрок не начнёт двигаться
                                float worldUnitsPerPixel = (camH * 2.0f / zoom) / (p1.y - p0.y);
                                cameraPos.x -= delta.x * worldUnitsPerPixel;
                                cameraPos.y += delta.y * worldUnitsPerPixel;
                                camera.SetPosition(cameraPos);
                            }
                            ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
                        } else {
                            isPanningCamera = false;
                        }
                    }

                    // Горячая клавиша фокусировки / центрирования вида (F или Home)
                    if (isHovered && (ImGui::IsKeyPressed(ImGuiKey_F) || ImGui::IsKeyPressed(ImGuiKey_Home))) {
                        centerCamera(true);
                    }

                    // Определение наведения курсора (Hover)
                    uint32_t hoveredEntity = 0;
                    if (isHovered && !isDraggingEntity && !isPanningCamera) {
                        float hitDistSq = 1e9f;
                        for (uint32_t id : scene.GetEntities()) {
                            if (!scene.HasComponent<Engine::TransformComponent>(id)) continue;
                            auto& tc = scene.GetComponent<Engine::TransformComponent>(id);
                            float hw = std::max(std::abs(tc.Scale.x) * 0.5f, 0.40f);
                            float hh = std::max(std::abs(tc.Scale.y) * 0.5f, 0.40f);
                            if (worldMouse.x >= tc.Position.x - hw && worldMouse.x <= tc.Position.x + hw &&
                                worldMouse.y >= tc.Position.y - hh && worldMouse.y <= tc.Position.y + hh) {
                                float distSq = glm::dot(tc.Position - worldMouse, tc.Position - worldMouse);
                                if (distSq < hitDistSq) {
                                    hitDistSq = distSq;
                                    hoveredEntity = id;
                                }
                            }
                        }
                        if (hoveredEntity != 0) {
                            ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                        }
                    }

                    // Перетаскивание и выделение объектов мышью
                    if (isHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !panWithSpace) {
                        if (hoveredEntity != 0) {
                            selectedEntity = hoveredEntity;
                            isDraggingEntity = true;
                            isPanningCamera = false;
                            dragOffset = scene.GetComponent<Engine::TransformComponent>(selectedEntity).Position - worldMouse;
                        } else {
                            // Клик по пустому фону холста: снимаем выделение и начинаем панорамирование сцены!
                            selectedEntity = 0;
                            isDraggingEntity = false;
                            isPanningCamera = true;
                        }
                    }

                    if (isDraggingEntity) {
                        ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
                        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                            if (selectedEntity != 0 && scene.GetEntities().count(selectedEntity) &&
                                scene.HasComponent<Engine::TransformComponent>(selectedEntity)) {
                                if (selectedEntity == playerId && cameraFollowPlayer) {
                                    panPausedFollow = false;
                                }
                                // Плавная автопрокрутка у краёв при перетаскивании объекта к границам вьюпорта
                                constexpr float edgeMargin = 50.0f;
                                constexpr float edgeSpeed  = 18.0f;
                                glm::vec2 edgeScroll{0.0f, 0.0f};
                                if (mousePos.x < p0.x + edgeMargin && mousePos.x >= p0.x)
                                    edgeScroll.x = -(1.0f - (mousePos.x - p0.x) / edgeMargin);
                                else if (mousePos.x > p1.x - edgeMargin && mousePos.x <= p1.x)
                                    edgeScroll.x =  (1.0f - (p1.x - mousePos.x) / edgeMargin);
                                if (mousePos.y < p0.y + edgeMargin && mousePos.y >= p0.y)
                                    edgeScroll.y =  (1.0f - (mousePos.y - p0.y) / edgeMargin);
                                else if (mousePos.y > p1.y - edgeMargin && mousePos.y <= p1.y)
                                    edgeScroll.y = -(1.0f - (p1.y - mousePos.y) / edgeMargin);
                                if (edgeScroll.x != 0.0f || edgeScroll.y != 0.0f) {
                                    cameraPos.x += (edgeScroll.x * edgeSpeed / zoom) * dt;
                                    cameraPos.y += (edgeScroll.y * edgeSpeed / zoom) * dt;
                                    camera.SetPosition(cameraPos);
                                }

                                auto& tc = scene.GetComponent<Engine::TransformComponent>(selectedEntity);
                                glm::vec2 newPos = worldMouse + dragOffset;
                                if (snapToGrid) {
                                    newPos.x = std::round(newPos.x / gridSize) * gridSize;
                                    newPos.y = std::round(newPos.y / gridSize) * gridSize;
                                }
                                tc.Position = newPos;

                                if (physics && scene.HasComponent<Engine::RigidBodyComponent>(selectedEntity)) {
                                    auto& rb = scene.GetComponent<Engine::RigidBodyComponent>(selectedEntity);
                                    if (rb.Initialized && b2Body_IsValid(rb.BodyId)) {
                                        physics->SetTransform(rb.BodyId, newPos, glm::radians(tc.Rotation));
                                    }
                                }
                                if (scene.HasComponent<Engine::CollectibleComponent>(selectedEntity)) {
                                    scene.GetComponent<Engine::CollectibleComponent>(selectedEntity).BaseY = newPos.y;
                                }
                            }
                        } else {
                            isDraggingEntity = false;
                        }
                    }

                    // Контекстное меню по правой кнопке мыши
                    if (isHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
                        if (hoveredEntity != 0) {
                            selectedEntity = hoveredEntity;
                        }
                        rmbSpawnWorldPos = worldMouse;
                        if (snapToGrid) {
                            rmbSpawnWorldPos.x = std::round(rmbSpawnWorldPos.x / gridSize) * gridSize;
                            rmbSpawnWorldPos.y = std::round(rmbSpawnWorldPos.y / gridSize) * gridSize;
                        }
                        ImGui::OpenPopup("ViewportContextMenu");
                    }

                    if (ImGui::BeginPopup("ViewportContextMenu")) {
                        char spawnHeader[64];
                        snprintf(spawnHeader, sizeof(spawnHeader), "Create at (%.1f, %.1f):", rmbSpawnWorldPos.x, rmbSpawnWorldPos.y);
                        ImGui::TextColored(ImVec4(0.3f, 0.85f, 1.0f, 1.0f), "%s", spawnHeader);
                        ImGui::Separator();
                        if (ImGui::MenuItem("Create Platform here")) {
                            createPlatformAt(rmbSpawnWorldPos);
                        }
                        if (ImGui::MenuItem("Create Crate here")) {
                            createCrateAt(rmbSpawnWorldPos);
                        }
                        if (ImGui::MenuItem("Create Coin here")) {
                            createCoinAt(rmbSpawnWorldPos);
                        }
                        if (ImGui::MenuItem("Create Sprite Box here")) {
                            createSpriteAt(rmbSpawnWorldPos);
                        }
                        if (selectedEntity != 0 && scene.GetEntities().count(selectedEntity)) {
                            ImGui::Separator();
                            ImGui::TextDisabled("Selected Entity Actions:");
                            if (ImGui::MenuItem("Duplicate (Ctrl+D)")) {
                                duplicateEntity(selectedEntity, {1.0f, 0.0f});
                            }
                            if (ImGui::MenuItem("Mirror X (Across X=0)")) {
                                duplicateEntitySymmetrically(selectedEntity, true, false);
                            }
                            if (ImGui::MenuItem("Mirror Y (Across Y=0)")) {
                                duplicateEntitySymmetrically(selectedEntity, false, true);
                            }
                            ImGui::Separator();
                            if (ImGui::MenuItem("Delete (Del)")) {
                                deleteSelectedEntity();
                            }
                        }
                        ImGui::EndPopup();
                    }

                    // Обрезаем все поверх-рисуемые оверлеи строго по границам изображения вьюпорта
                    draw->PushClipRect(p0, p1, true);

                    // Визуальная сетка привязки (показывается, когда включён Snap)
                    if (snapToGrid && gridSize > 0.05f) {
                        glm::vec4 tlW = invVP * glm::vec4(-1.0f,  1.0f, 0.0f, 1.0f);
                        glm::vec4 brW = invVP * glm::vec4( 1.0f, -1.0f, 0.0f, 1.0f);
                        float pxPerCell = std::abs(worldToScreen({gridSize, 0.0f}).x - worldToScreen({0.0f, 0.0f}).x);
                        if (pxPerCell >= 8.0f) {
                            float startX = std::floor(std::min(tlW.x, brW.x) / gridSize) * gridSize;
                            float endX   = std::ceil(std::max(tlW.x, brW.x) / gridSize) * gridSize;
                            float startY = std::floor(std::min(tlW.y, brW.y) / gridSize) * gridSize;
                            float endY   = std::ceil(std::max(tlW.y, brW.y) / gridSize) * gridSize;
                            ImU32 gridCol = IM_COL32(140, 175, 220, 32);
                            for (float gx = startX; gx <= endX; gx += gridSize) {
                                float sx = worldToScreen({gx, 0.0f}).x;
                                draw->AddLine(ImVec2(sx, p0.y), ImVec2(sx, p1.y), gridCol, 1.0f);
                            }
                            for (float gy = startY; gy <= endY; gy += gridSize) {
                                float sy = worldToScreen({0.0f, gy}).y;
                                draw->AddLine(ImVec2(p0.x, sy), ImVec2(p1.x, sy), gridCol, 1.0f);
                            }
                        }
                    }

                    // Подсветка объекта при наведении (голубой цвет)
                    if (hoveredEntity != 0 && hoveredEntity != selectedEntity &&
                        scene.HasComponent<Engine::TransformComponent>(hoveredEntity)) {
                        auto& htc = scene.GetComponent<Engine::TransformComponent>(hoveredEntity);
                        float hw = htc.Scale.x * 0.5f;
                        float hh = htc.Scale.y * 0.5f;
                        ImVec2 hs1 = worldToScreen({htc.Position.x - hw, htc.Position.y + hh});
                        ImVec2 hs2 = worldToScreen({htc.Position.x + hw, htc.Position.y - hh});
                        float hlX = std::min(hs1.x, hs2.x);
                        float hrX = std::max(hs1.x, hs2.x);
                        float htY = std::min(hs1.y, hs2.y);
                        float hbY = std::max(hs1.y, hs2.y);
                        draw->AddRect(ImVec2(hlX - 2, htY - 2), ImVec2(hrX + 2, hbY + 2),
                                      IM_COL32(80, 200, 255, 180), 2.0f, 0, 1.5f);
                    }

                    // Визуальные оверлеи: рамка выделения и силуэт симметрии
                    if (selectedEntity != 0 && scene.GetEntities().count(selectedEntity) &&
                        scene.HasComponent<Engine::TransformComponent>(selectedEntity)) {
                        auto& tc = scene.GetComponent<Engine::TransformComponent>(selectedEntity);
                        float hw = tc.Scale.x * 0.5f;
                        float hh = tc.Scale.y * 0.5f;

                        ImVec2 s1 = worldToScreen({tc.Position.x - hw, tc.Position.y + hh});
                        ImVec2 s2 = worldToScreen({tc.Position.x + hw, tc.Position.y - hh});
                        float leftX = std::min(s1.x, s2.x);
                        float rightX = std::max(s1.x, s2.x);
                        float topY = std::min(s1.y, s2.y);
                        float botY = std::max(s1.y, s2.y);

                        // Подсветка рамки выделения и чёткие угловые маркеры
                        draw->AddRect(ImVec2(leftX - 2, topY - 2), ImVec2(rightX + 2, botY + 2),
                                      IM_COL32(255, 215, 0, 255), 2.0f, 0, 2.0f);
                        constexpr float hSz = 3.5f;
                        ImU32 handleCol = IM_COL32(255, 235, 110, 255);
                        draw->AddRectFilled(ImVec2(leftX - 2 - hSz, topY - 2 - hSz), ImVec2(leftX - 2 + hSz, topY - 2 + hSz), handleCol);
                        draw->AddRectFilled(ImVec2(rightX + 2 - hSz, topY - 2 - hSz), ImVec2(rightX + 2 + hSz, topY - 2 + hSz), handleCol);
                        draw->AddRectFilled(ImVec2(leftX - 2 - hSz, botY + 2 - hSz), ImVec2(leftX - 2 + hSz, botY + 2 + hSz), handleCol);
                        draw->AddRectFilled(ImVec2(rightX + 2 - hSz, botY + 2 - hSz), ImVec2(rightX + 2 + hSz, botY + 2 + hSz), handleCol);

                        // Подпись над сущностью
                        std::string selTag = "Entity";
                        if (scene.HasComponent<Engine::TagComponent>(selectedEntity)) {
                            selTag = scene.GetComponent<Engine::TagComponent>(selectedEntity).Name;
                        }
                        char badgeTxt[64];
                        snprintf(badgeTxt, sizeof(badgeTxt), "%s (%.1f, %.1f)", selTag.c_str(), tc.Position.x, tc.Position.y);
                        ImVec2 bSz = ImGui::CalcTextSize(badgeTxt);
                        draw->AddRectFilled(ImVec2(leftX, topY - bSz.y - 6),
                                            ImVec2(leftX + bSz.x + 8, topY - 2),
                                            IM_COL32(20, 20, 30, 220), 3.0f);
                        draw->AddText(ImVec2(leftX + 4, topY - bSz.y - 4), IM_COL32(255, 220, 80, 255), badgeTxt);

                        // Силуэт симметрии (относительно оси X = 0)
                        if (showSymmetryPreview) {
                            glm::vec2 symPos = {-tc.Position.x, tc.Position.y};
                            ImVec2 gs1 = worldToScreen({symPos.x - hw, symPos.y + hh});
                            ImVec2 gs2 = worldToScreen({symPos.x + hw, symPos.y - hh});
                            float gLeftX = std::min(gs1.x, gs2.x);
                            float gRightX = std::max(gs1.x, gs2.x);
                            float gTopY = std::min(gs1.y, gs2.y);
                            float gBotY = std::max(gs1.y, gs2.y);

                            draw->AddRectFilled(ImVec2(gLeftX, gTopY), ImVec2(gRightX, gBotY),
                                                IM_COL32(0, 220, 255, 60), 2.0f);
                            draw->AddRect(ImVec2(gLeftX, gTopY), ImVec2(gRightX, gBotY),
                                          IM_COL32(0, 220, 255, 220), 2.0f, 0, 1.5f);

                            ImVec2 cOrig = worldToScreen(tc.Position);
                            ImVec2 cSym = worldToScreen(symPos);
                            draw->AddLine(cOrig, cSym, IM_COL32(0, 220, 255, 140), 1.5f);

                            draw->AddText(ImVec2(gLeftX, gTopY - 16), IM_COL32(0, 240, 255, 240), "[Sym X Ghost]");
                        }
                    }

                    if (gameState.GameOver) {
                        draw->AddRectFilled(p0, p1, IM_COL32(0, 0, 0, 160));

                        float cx = (p0.x + p1.x) * 0.5f;
                        float cy = (p0.y + p1.y) * 0.45f;
                        const char* title = gameState.Won ? "YOU WIN!" : "GAME OVER";
                        ImU32 titleCol = gameState.Won ? IM_COL32(60, 255, 60, 255) : IM_COL32(255, 60, 60, 255);

                        ImGui::SetWindowFontScale(2.5f);
                        ImVec2 tsz = ImGui::CalcTextSize(title);
                        draw->AddText(ImVec2(cx - tsz.x * 0.5f, cy - tsz.y * 0.5f), titleCol, title);

                        ImGui::SetWindowFontScale(1.2f);
                        const char* sub = gameState.Won ? "All coins collected! Press R to play again" : "Fell into abyss! Press R to Restart";
                        ImVec2 ssz = ImGui::CalcTextSize(sub);
                        draw->AddText(ImVec2(cx - ssz.x * 0.5f, cy + 32.0f), IM_COL32(240, 240, 240, 255), sub);
                        ImGui::SetWindowFontScale(1.0f);
                    }

                    // Полупрозрачный тёмный бейдж статуса в левом верхнем углу вьюпорта
                    {
                        char coordBuf[280];
                        if (isHovered) {
                            snprintf(coordBuf, sizeof(coordBuf),
                                     "Map: %s   |   Mouse: (%.1f, %.1f)   |   Cam: (%.1f, %.1f)   |   Drag: Pan  |  F: Center",
                                     currentMapName.c_str(), worldMouse.x, worldMouse.y,
                                     cameraPos.x, cameraPos.y);
                        } else {
                            snprintf(coordBuf, sizeof(coordBuf),
                                     "Map: %s   |   Cam: (%.1f, %.1f)",
                                     currentMapName.c_str(), cameraPos.x, cameraPos.y);
                        }
                        ImVec2 textSz = ImGui::CalcTextSize(coordBuf);
                        ImVec2 bMin(p0.x + 8, p0.y + 8);
                        ImVec2 bMax(p0.x + textSz.x + 22, p0.y + textSz.y + 16);
                        draw->AddRectFilled(bMin, bMax, IM_COL32(14, 16, 23, 215), 5.0f);
                        draw->AddRect(bMin, bMax, IM_COL32(75, 95, 130, 140), 5.0f);
                        draw->AddText(ImVec2(p0.x + 15, p0.y + 12), IM_COL32(205, 225, 248, 255), coordBuf);
                    }

                    draw->PopClipRect();
                }
            }
            ImGui::End();
            ImGui::PopStyleVar();

            // Панель управления (верх-право)
            ImGui::SetNextWindowPos(ImVec2(workPos.x + pad + hierW + pad + viewW + pad, topY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(ctrlW, topH), ImGuiCond_Always);
            ImGui::Begin("Controls", nullptr, staticWindowFlags);
            {
                ImGui::Text("Score: %d  |  Coins: %d/%d  |  Time: %.1fs",
                            gameState.Score, gameState.Collected, gameState.TotalCoins, gameState.GameTime);
                if (gameState.Won) ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.2f, 1.0f), "YOU WIN!");
                if (gameState.GameOver && !gameState.Won) ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "GAME OVER!");
                if (ImGui::Button("Restart Level (R)")) restartCurrentLevel();

                ImGui::Separator();
                ImGui::ColorEdit4("Background", &bgColor.r);
                if (ImGui::SliderFloat("Zoom (Q/E)", &zoom, 0.2f, 4.0f)) camera.SetZoom(zoom);
                ImGui::SameLine();
                if (ImGui::Button("1:1")) { zoom = 1.0f; camera.SetZoom(zoom); }

                ImGui::Separator();
                if (ImGui::CollapsingHeader("World Bounds (Red Frame)", ImGuiTreeNodeFlags_DefaultOpen)) {
                    ImGui::Checkbox("Show Frame", &showWorldBounds);
                    ImGui::SameLine();
                    ImGui::Checkbox("Show Axes (0, 0)", &showCoordAxes);
                    if (showWorldBounds) {
                        float halfW = (outerBoundsX.y - outerBoundsX.x) * 0.5f;
                        float halfH = (outerBoundsY.y - outerBoundsY.x) * 0.5f;
                        if (ImGui::SliderFloat("Width X", &halfW, 10.0f, 150.0f, "+/- %.0f"))
                            outerBoundsX = {-halfW, halfW};
                        if (ImGui::SliderFloat("Height Y", &halfH, 10.0f, 120.0f, "+/- %.0f"))
                            outerBoundsY = {-halfH, halfH};
                    }
                }

                ImGui::Separator();
                ImGui::TextDisabled("FPS: %.0f  |  Draws: %u  |  Quads: %u  |  Entities: %zu",
                                    1.0f / dt, stats.DrawCalls, stats.QuadCount, scene.GetEntityCount());
            }
            ImGui::End();

            // Иерархия сцены (верх-лево)
            ImGui::SetNextWindowPos(ImVec2(workPos.x + pad, topY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(hierW, topH), ImGuiCond_Always);
            ImGui::Begin("Scene Hierarchy", nullptr, staticWindowFlags);
            {
                ImGui::Text("Entities (%zu)", scene.GetEntityCount());
                ImGui::Separator();

                if (ImGui::Button("+ Platform")) createPlatformAt({cameraPos.x, cameraPos.y});
                ImGui::SameLine();
                if (ImGui::Button("+ Crate"))    createCrateAt({cameraPos.x, cameraPos.y + 1.0f});
                ImGui::SameLine();
                if (ImGui::Button("+ Coin"))     createCoinAt({cameraPos.x, cameraPos.y + 1.0f});
                ImGui::SameLine();
                if (ImGui::Button("+ Sprite"))   createSpriteAt({cameraPos.x, cameraPos.y});

                ImGui::Separator();
                ImGui::BeginChild("HierarchyList");
                for (uint32_t id : scene.GetEntities()) {
                    auto& tag = scene.GetComponent<Engine::TagComponent>(id);
                    ImGuiTreeNodeFlags f = ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_NoTreePushOnOpen;
                    if (selectedEntity == id) f |= ImGuiTreeNodeFlags_Selected;

                    const char* ico = "[E] ";
                    ImVec4 col = ImVec4(0.75f, 0.78f, 0.85f, 1.0f);
                    if (scene.HasComponent<Engine::NativeScriptComponent>(id)) {
                        ico = "[S] "; col = ImVec4(1.0f, 0.86f, 0.28f, 1.0f);
                    } else if (scene.HasComponent<Engine::CollectibleComponent>(id)) {
                        ico = "[C] "; col = ImVec4(1.0f, 0.72f, 0.22f, 1.0f);
                    } else if (scene.HasComponent<Engine::RigidBodyComponent>(id)) {
                        ico = "[P] "; col = ImVec4(0.58f, 0.78f, 0.98f, 1.0f);
                    }

                    ImGui::PushStyleColor(ImGuiCol_Text, col);
                    ImGui::TreeNodeEx((void*)(uintptr_t)id, f, "%s%s", ico, tag.Name.c_str());
                    ImGui::PopStyleColor();

                    if (ImGui::IsItemClicked()) selectedEntity = id;
                    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                        selectedEntity = id;
                        centerCamera(true);
                    }
                }
                ImGui::EndChild();
            }
            ImGui::End();

            // Свойства объекта (низ-право)
            ImGui::SetNextWindowPos(ImVec2(workPos.x + pad + consW + pad, botY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(propW, botH), ImGuiCond_Always);
            ImGui::Begin("Properties", nullptr, staticWindowFlags);
            {
                if(selectedEntity && scene.GetEntities().count(selectedEntity)){
                    auto& tag=scene.GetComponent<Engine::TagComponent>(selectedEntity);
                    char buf[128]; strncpy(buf,tag.Name.c_str(),sizeof(buf)); buf[127]=0;
                    if(ImGui::InputText("Name",buf,sizeof(buf))) tag.Name=buf;
                    ImGui::Separator();

                    // Трансформация
                    if(scene.HasComponent<Engine::TransformComponent>(selectedEntity)){
                        if(ImGui::CollapsingHeader("Transform",ImGuiTreeNodeFlags_DefaultOpen)){
                            auto& tc=scene.GetComponent<Engine::TransformComponent>(selectedEntity);
                            if (ImGui::DragFloat2("Position",&tc.Position.x,0.1f)) {
                                if (selectedEntity == playerId && cameraFollowPlayer) {
                                    panPausedFollow = false;
                                }
                                if (scene.HasComponent<Engine::RigidBodyComponent>(selectedEntity)) {
                                    auto& rb = scene.GetComponent<Engine::RigidBodyComponent>(selectedEntity);
                                    if (rb.Initialized && b2Body_IsValid(rb.BodyId)) {
                                        physics->SetTransform(rb.BodyId, tc.Position, glm::radians(tc.Rotation));
                                    }
                                }
                                if (scene.HasComponent<Engine::CollectibleComponent>(selectedEntity)) {
                                    scene.GetComponent<Engine::CollectibleComponent>(selectedEntity).BaseY = tc.Position.y;
                                }
                            }
                            if (ImGui::DragFloat("Rotation",&tc.Rotation,1.0f)) {
                                if (scene.HasComponent<Engine::RigidBodyComponent>(selectedEntity)) {
                                    auto& rb = scene.GetComponent<Engine::RigidBodyComponent>(selectedEntity);
                                    if (rb.Initialized && b2Body_IsValid(rb.BodyId)) {
                                        physics->SetTransform(rb.BodyId, tc.Position, glm::radians(tc.Rotation));
                                    }
                                }
                            }
                            if (ImGui::DragFloat2("Scale",&tc.Scale.x,0.05f,0.01f,100)) {
                                if (scene.HasComponent<Engine::RigidBodyComponent>(selectedEntity)) {
                                    scene.GetComponent<Engine::RigidBodyComponent>(selectedEntity).HalfSize = tc.Scale * 0.5f;
                                    rebuildRigidBody(selectedEntity);
                                }
                            }
                        }
                    }

                    // Спрайт
                    if(scene.HasComponent<Engine::SpriteComponent>(selectedEntity)){
                        if(ImGui::CollapsingHeader("Sprite",ImGuiTreeNodeFlags_DefaultOpen)){
                            auto& sc=scene.GetComponent<Engine::SpriteComponent>(selectedEntity);
                            ImGui::ColorEdit4("Color",&sc.Color.r);
                        }
                    }

                    // Физика
                    if(scene.HasComponent<Engine::RigidBodyComponent>(selectedEntity)){
                        if(ImGui::CollapsingHeader("RigidBody (Physics)",ImGuiTreeNodeFlags_DefaultOpen)){
                            auto& rb=scene.GetComponent<Engine::RigidBodyComponent>(selectedEntity);
                            int typeIdx = (rb.Type == Engine::BodyType::Dynamic) ? 1 : 0;
                            const char* bodyTypes[] = { "Static", "Dynamic" };
                            bool changed = false;
                            if (ImGui::Combo("Body Type", &typeIdx, bodyTypes, 2)) {
                                rb.Type = (typeIdx == 1) ? Engine::BodyType::Dynamic : Engine::BodyType::Static;
                                if (rb.Type == Engine::BodyType::Dynamic && rb.Density <= 0.0f) rb.Density = 1.0f;
                                changed = true;
                            }
                            changed |= ImGui::DragFloat2("Half Size",&rb.HalfSize.x, 0.05f, 0.01f, 100.0f);
                            changed |= ImGui::DragFloat("Density",&rb.Density, 0.1f, 0.0f, 100.0f);
                            changed |= ImGui::DragFloat("Friction",&rb.Friction, 0.05f, 0.0f, 5.0f);
                            if (changed) rebuildRigidBody(selectedEntity);
                        }
                    }

                    // Собираемый предмет
                    if(scene.HasComponent<Engine::CollectibleComponent>(selectedEntity)){
                        if(ImGui::CollapsingHeader("Collectible",ImGuiTreeNodeFlags_DefaultOpen)){
                            auto& cc=scene.GetComponent<Engine::CollectibleComponent>(selectedEntity);
                            ImGui::DragInt("Score Value",&cc.ScoreValue,1,1,100);
                            ImGui::DragFloat("Bob Speed",&cc.BobSpeed,0.1f,0,10);
                            ImGui::Text("Collected: %s", cc.Collected?"Yes":"No");
                        }
                    }

                    // Скрипт
                    if(scene.HasComponent<Engine::NativeScriptComponent>(selectedEntity)){
                        if(ImGui::CollapsingHeader("Script",ImGuiTreeNodeFlags_DefaultOpen)){
                            auto& nsc=scene.GetComponent<Engine::NativeScriptComponent>(selectedEntity);
                            if(auto* pc=dynamic_cast<PlayerController*>(nsc.Instance)){
                                ImGui::Text("PlayerController");
                                ImGui::DragFloat("Speed",&pc->MoveSpeed,0.5f,1,30);
                                ImGui::DragFloat("Jump",&pc->JumpImpulse,0.5f,1,30);
                            } else ImGui::Text("Script active");
                        }
                    }

                    ImGui::Separator();
                    if (ImGui::Button("+ Add Component...")) {
                        ImGui::OpenPopup("AddComponentPopup");
                    }
                    if (ImGui::BeginPopup("AddComponentPopup")) {
                        if (!scene.HasComponent<Engine::SpriteComponent>(selectedEntity)) {
                            if (ImGui::MenuItem("Sprite Component (Visible Sprite)")) {
                                scene.AddComponent<Engine::SpriteComponent>(selectedEntity,
                                    Engine::SpriteComponent{{0.4f, 0.8f, 0.4f, 1.0f}});
                            }
                        }
                        if (!scene.HasComponent<Engine::RigidBodyComponent>(selectedEntity)) {
                            if (ImGui::MenuItem("RigidBody Component (Physics)")) {
                                auto& tc = scene.GetComponent<Engine::TransformComponent>(selectedEntity);
                                scene.AddComponent<Engine::RigidBodyComponent>(selectedEntity,
                                    Engine::RigidBodyComponent{Engine::BodyType::Dynamic, {}, tc.Scale * 0.5f, 1.0f, 0.4f, false});
                                rebuildRigidBody(selectedEntity);
                            }
                        }
                        if (!scene.HasComponent<Engine::CollectibleComponent>(selectedEntity)) {
                            if (ImGui::MenuItem("Collectible Component (Coin)")) {
                                auto& cc = scene.AddComponent<Engine::CollectibleComponent>(selectedEntity);
                                cc.BaseY = scene.GetComponent<Engine::TransformComponent>(selectedEntity).Position.y;
                                if (scene.HasComponent<Engine::SpriteComponent>(selectedEntity)) {
                                    scene.GetComponent<Engine::SpriteComponent>(selectedEntity).Texture = &coinTex;
                                }
                                gameState.TotalCoins = Engine::GameSystems::CountCollectibles(scene);
                            }
                        }
                        ImGui::EndPopup();
                    }

                    ImGui::Separator();
                    ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(0.7f,0.15f,0.15f,1));
                    if(ImGui::Button("Delete Entity (Del)", ImVec2(-1, 0))){
                        deleteSelectedEntity();
                    }
                    ImGui::PopStyleColor();
                } else ImGui::Text("Select an entity");
            }
            ImGui::End();

            // Консоль (низ-лево)
            ImGui::SetNextWindowPos(ImVec2(workPos.x + pad, botY), ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(consW, botH), ImGuiCond_Always);
            ImGui::Begin("Console", nullptr, staticWindowFlags);
            {
                if(ImGui::Button("Clear")) g_Log.clear();
                ImGui::Separator();
                ImGui::BeginChild("S");
                for(auto& m:g_Log){
                    ImVec4 c={0.72f,0.78f,0.88f,1.0f};
                    if(m.find("[ERROR]")!=std::string::npos) c={1.0f,0.38f,0.38f,1.0f};
                    else if(m.find("[WARN]")!=std::string::npos) c={1.0f,0.82f,0.28f,1.0f};
                    ImGui::PushStyleColor(ImGuiCol_Text,c);
                    ImGui::TextUnformatted(m.c_str());
                    ImGui::PopStyleColor();
                }
                if(ImGui::GetScrollY()>=ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1);
                ImGui::EndChild();
            }
            ImGui::End();

            // Окно менеджера карт
            if (showMapsManagerWindow) {
                ImGui::SetNextWindowPos(ImVec2(workPos.x + workSize.x * 0.5f, workPos.y + workSize.y * 0.5f),
                                        ImGuiCond_Always, ImVec2(0.5f, 0.5f));
                ImGui::SetNextWindowSize(ImVec2(520, 360), ImGuiCond_Always);
                if (ImGui::Begin("Maps Manager", &showMapsManagerWindow, staticWindowFlags)) {
                    auto availableMaps = ScanAvailableMaps();

                    ImGui::Text("Saved Maps in 'assets/scenes/': %zu", availableMaps.size());
                    ImGui::Separator();

                    // Левая колонка: список карт
                    ImGui::BeginChild("MapListPane", ImVec2(240, 220), true);
                    if (selectedMapIndex >= (int)availableMaps.size()) selectedMapIndex = (int)availableMaps.size() - 1;
                    if (selectedMapIndex < 0 && !availableMaps.empty()) selectedMapIndex = 0;

                    for (int i = 0; i < (int)availableMaps.size(); ++i) {
                        bool isSel = (i == selectedMapIndex);
                        bool isCurrent = (!currentMapFilePath.empty() && availableMaps[i].FullPath == currentMapFilePath);
                        std::string itemText = availableMaps[i].Name + (isCurrent ? "  *" : "");
                        if (ImGui::Selectable(itemText.c_str(), isSel)) {
                            selectedMapIndex = i;
                        }
                        if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                            loadSceneFile(availableMaps[i].FullPath);
                        }
                    }
                    if (availableMaps.empty()) {
                        ImGui::TextDisabled("No maps found.");
                    }
                    ImGui::EndChild();

                    ImGui::SameLine();

                    // Правая колонка: сведения о карте и действия
                    ImGui::BeginChild("MapDetailsPane", ImVec2(0, 220), false);
                    if (selectedMapIndex >= 0 && selectedMapIndex < (int)availableMaps.size()) {
                        const auto& selMap = availableMaps[selectedMapIndex];
                        ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.2f, 1.0f), "Map: %s", selMap.Name.c_str());
                        ImGui::Text("File: %s", selMap.Filename.c_str());
                        ImGui::Text("Size: %.1f KB", selMap.FileSizeBytes / 1024.0f);
                        if (!currentMapFilePath.empty() && selMap.FullPath == currentMapFilePath) {
                            ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "[Currently Loaded]");
                        }
                        ImGui::Spacing();
                        ImGui::Separator();
                        ImGui::Spacing();

                        if (ImGui::Button("Load Map", ImVec2(120, 26))) {
                            loadSceneFile(selMap.FullPath);
                        }

                        ImGui::Spacing();
                        if (ImGui::Button("Rename...", ImVec2(120, 26))) {
                            mapTargetForAction = selMap.FullPath;
                            snprintf(renameMapInputBuf, sizeof(renameMapInputBuf), "%s", selMap.Name.c_str());
                            showRenameModal = true;
                        }

                        ImGui::Spacing();
                        if (ImGui::Button("Duplicate", ImVec2(120, 26))) {
                            std::string newName = selMap.Name + "_copy";
                            std::string newPath = "assets/scenes/" + newName + ".json";
                            int copyIdx = 2;
                            while (std::filesystem::exists(newPath)) {
                                newName = selMap.Name + "_copy" + std::to_string(copyIdx++);
                                newPath = "assets/scenes/" + newName + ".json";
                            }
                            try {
                                std::filesystem::copy_file(selMap.FullPath, newPath);
                                Log("[INFO] Map duplicated: " + newPath);
                            } catch (const std::exception& e) {
                                Log(std::string("[ERROR] Failed to duplicate map: ") + e.what());
                            }
                        }

                        ImGui::Spacing();
                        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.15f, 0.15f, 1.0f));
                        if (ImGui::Button("Delete", ImVec2(120, 26))) {
                            mapTargetForAction = selMap.FullPath;
                            showDeleteConfirmModal = true;
                        }
                        ImGui::PopStyleColor();
                    } else {
                        ImGui::TextDisabled("Select a map from the list");
                    }
                    ImGui::EndChild();

                    ImGui::Separator();
                    // Низ окна: быстрое сохранение текущей сцены как новой карты
                    ImGui::Text("Save Current Scene as New Map:");
                    static char quickSaveBuf[64] = "MyNewLevel";
                    ImGui::SetNextItemWidth(180);
                    ImGui::InputText("##QuickSaveName", quickSaveBuf, sizeof(quickSaveBuf));
                    ImGui::SameLine();
                    if (ImGui::Button("Save As", ImVec2(100, 0))) {
                        std::string sName = SanitizeMapName(quickSaveBuf);
                        if (!sName.empty()) {
                            saveMapToFile("assets/scenes/" + sName + ".json");
                        }
                    }

                    ImGui::End();
                }
            }

            // Модальное окно: сохранить карту как
            if (showSaveAsModal) {
                ImGui::OpenPopup("Save Map As##Modal");
            }
            if (ImGui::BeginPopupModal("Save Map As##Modal", &showSaveAsModal, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Text("Enter map name:");
                ImGui::SetNextItemWidth(260);
                bool enterPressed = ImGui::InputText("##SaveAsName", mapNameInputBuf, sizeof(mapNameInputBuf),
                                                     ImGuiInputTextFlags_EnterReturnsTrue);
                std::string sanitized = SanitizeMapName(mapNameInputBuf);
                std::string previewPath = "assets/scenes/" + sanitized + ".json";
                ImGui::TextDisabled("File: %s", previewPath.c_str());
                if (std::filesystem::exists(previewPath)) {
                    ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Warning: File already exists and will be overwritten!");
                }
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                if (ImGui::Button("Save", ImVec2(100, 0)) || enterPressed) {
                    if (!sanitized.empty()) {
                        saveMapToFile(previewPath);
                        showSaveAsModal = false;
                        ImGui::CloseCurrentPopup();
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel", ImVec2(100, 0))) {
                    showSaveAsModal = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            // Модальное окно: переименовать карту
            if (showRenameModal) {
                ImGui::OpenPopup("Rename Map##Modal");
            }
            if (ImGui::BeginPopupModal("Rename Map##Modal", &showRenameModal, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Text("Enter new name for map:");
                ImGui::SetNextItemWidth(260);
                bool enterPressed = ImGui::InputText("##RenameInput", renameMapInputBuf, sizeof(renameMapInputBuf),
                                                     ImGuiInputTextFlags_EnterReturnsTrue);
                std::string sanitized = SanitizeMapName(renameMapInputBuf);
                std::string newPath = "assets/scenes/" + sanitized + ".json";
                ImGui::TextDisabled("New target: %s", newPath.c_str());

                bool fileConflict = (newPath != mapTargetForAction && std::filesystem::exists(newPath));
                if (fileConflict) {
                    ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "Error: A map with this name already exists!");
                }
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                if ((ImGui::Button("Rename", ImVec2(100, 0)) || enterPressed) && !fileConflict) {
                    if (!sanitized.empty() && std::filesystem::exists(mapTargetForAction)) {
                        try {
                            std::filesystem::rename(mapTargetForAction, newPath);
                            Log("[INFO] Map renamed: " + mapTargetForAction + " -> " + newPath);
                            if (currentMapFilePath == mapTargetForAction) {
                                currentMapFilePath = newPath;
                                currentMapName = sanitized;
                            }
                            if (activeScenePath == mapTargetForAction) {
                                activeScenePath = newPath;
                            }
                            showRenameModal = false;
                            ImGui::CloseCurrentPopup();
                        } catch (const std::exception& e) {
                            Log(std::string("[ERROR] Failed to rename map: ") + e.what());
                        }
                    }
                }
                ImGui::SameLine();
                if (ImGui::Button("Cancel", ImVec2(100, 0))) {
                    showRenameModal = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            // Модальное окно: подтверждение удаления карты
            if (showDeleteConfirmModal) {
                ImGui::OpenPopup("Delete Map?##Modal");
            }
            if (ImGui::BeginPopupModal("Delete Map?##Modal", &showDeleteConfirmModal, ImGuiWindowFlags_AlwaysAutoResize)) {
                std::string delStem = std::filesystem::path(mapTargetForAction).stem().string();
                ImGui::Text("Are you sure you want to permanently delete '%s'?", delStem.c_str());
                ImGui::TextDisabled("File: %s", mapTargetForAction.c_str());
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
                if (ImGui::Button("Yes, Delete", ImVec2(120, 0))) {
                    try {
                        if (std::filesystem::exists(mapTargetForAction)) {
                            std::filesystem::remove(mapTargetForAction);
                            Log("[INFO] Map deleted: " + mapTargetForAction);
                            if (currentMapFilePath == mapTargetForAction) {
                                currentMapFilePath = "";
                                currentMapName = "Untitled";
                            }
                        }
                    } catch (const std::exception& e) {
                        Log(std::string("[ERROR] Failed to delete map: ") + e.what());
                    }
                    showDeleteConfirmModal = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::PopStyleColor();

                ImGui::SameLine();
                if (ImGui::Button("Cancel", ImVec2(100, 0))) {
                    showDeleteConfirmModal = false;
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            Engine::ImGuiLayer::End();
        }

        window.OnUpdate();
    }

    Engine::ImGuiLayer::Shutdown();
    Engine::Renderer2D::Shutdown();
    return 0;
}
