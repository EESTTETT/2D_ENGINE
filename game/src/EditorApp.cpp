#include "EditorApp.hpp"
#include "EditorLog.hpp"
#include "PlayerController.hpp"

#include "engine/editor/ImGuiLayer.hpp"

#include <glad/gl.h>
#include <SFML/Window.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>

EditorApp::EditorApp()
    : m_Camera(-12.0f * (1280.0f / 720.0f), 12.0f * (1280.0f / 720.0f), -12.0f, 12.0f) {
    // запускаем подсистемы движка: логгер, окно с OpenGL 3.3, пакетный 2D-рендерер и интерфейс ImGui
    Engine::Logger::Init();
    Engine::WindowProps props;
    props.Title = "My2DEngine";
    props.Width = 1440;
    props.Height = 900;
    m_Window = std::make_unique<Engine::Window>(props);

    Engine::Renderer2D::Init();
    Engine::ImGuiLayer::Init(m_Window->GetNativeWindow());

    // закадровый буфер для вывода сцены внутрь панели Viewport и текстуры
    m_SceneFB  = std::make_unique<Engine::Framebuffer>(1280, 720);
    m_CrateTex = std::make_unique<Engine::Texture2D>("assets/textures/crate.png");
    m_CoinTex  = std::make_unique<Engine::Texture2D>("assets/textures/coin.png");

    // регистрируем текстуры по строковым именам, чтобы сериализатор умел писать и читать их из JSON
    Engine::SceneSerializer::RegisterTexture("crate", m_CrateTex.get());
    Engine::SceneSerializer::RegisterTexture("coin",  m_CoinTex.get());

    // загружаем звуки прыжка и подбора монеты
    m_Audio.LoadSound("jump",    "assets/audio/jump.wav");
    m_Audio.LoadSound("collect", "assets/audio/collect.wav");

    BuildDemoScene();
}

EditorApp::~EditorApp() {
    // сначала освобождаем сущности сцены, физику и OpenGL-объекты, пока контекст окна еще активен
    auto ids = m_Scene.GetEntities();
    for (uint32_t id : ids) {
        m_Scene.DestroyEntity(Engine::Entity(id, &m_Scene));
    }
    m_Physics.reset();
    m_CoinTex.reset();
    m_CrateTex.reset();
    m_SceneFB.reset();

    Engine::ImGuiLayer::Shutdown();
    Engine::Renderer2D::Shutdown();
    m_Window.reset();
}

void EditorApp::BindLoadedScene() {
    m_PlayerId = 0;
    for (uint32_t id : m_Scene.GetEntities()) {
        if (m_Scene.GetComponent<Engine::TagComponent>(id).Name == "Player") {
            m_PlayerId = id;
            if (!m_Scene.HasComponent<Engine::NativeScriptComponent>(id)) {
                m_Scene.AddComponent<Engine::NativeScriptComponent>(id).Bind<PlayerController>();
            }
        }
    }
    m_GameState.Reset();
    m_GameState.TotalCoins = Engine::GameSystems::CountCollectibles(m_Scene);
}

void EditorApp::BuildDemoScene() {
    m_CurrentMapFilePath = "";
    m_CurrentMapName = "Demo Map (12 Coins)";
    m_Physics = std::make_unique<Engine::PhysicsWorld>(glm::vec2{0.0f, -20.0f});
    Engine::SceneSerializer::Load(m_Scene, "assets/demo_scene.json");
    BindLoadedScene();
    m_CameraPos = glm::vec3(0.0f, 6.0f, 0.0f);
    m_Camera.SetPosition(m_CameraPos);
    m_PanPausedFollow = false;
    EditorLog::Add("[INFO] Demo scene loaded: " + std::to_string(m_Scene.GetEntityCount()) +
                   " entities, " + std::to_string(m_GameState.TotalCoins) + " coins.");
}

void EditorApp::SaveMapToFile(const std::string& path) {
    namespace fs = std::filesystem;
    fs::path p(path);
    if (p.has_parent_path() && !fs::exists(p.parent_path())) {
        fs::create_directories(p.parent_path());
    }
    Engine::SceneSerializer::Save(m_Scene, path);
    m_CurrentMapFilePath = path;
    m_CurrentMapName = p.stem().string();
    m_ActiveScenePath = path;
    EditorLog::Add("[INFO] Map saved to: " + path);
}

void EditorApp::LoadSceneFile(const std::string& path) {
    m_Physics = std::make_unique<Engine::PhysicsWorld>(glm::vec2{0.0f, -20.0f});
    Engine::SceneSerializer::Load(m_Scene, path);
    BindLoadedScene();

    if (m_PlayerId != 0) {
        m_SelectedEntity = m_PlayerId;
        if (m_Scene.HasComponent<Engine::TransformComponent>(m_PlayerId)) {
            auto& ptc = m_Scene.GetComponent<Engine::TransformComponent>(m_PlayerId);
            m_CameraPos = glm::vec3(ptc.Position.x, ptc.Position.y + 2.0f, 0.0f);
            m_Camera.SetPosition(m_CameraPos);
        }
    }

    m_IsPlaying = true;
    m_PanPausedFollow = false;
    m_ActiveScenePath = path;
    if (std::filesystem::path(path).filename().string() != "active_run.json") {
        m_CurrentMapFilePath = path;
        m_CurrentMapName = std::filesystem::path(path).stem().string();
    }
    EditorLog::Add("[INFO] Map loaded: " + path + " (" + std::to_string(m_GameState.TotalCoins) + " coins)");
}

void EditorApp::RestartCurrentLevel() {
    if (!m_ActiveScenePath.empty() && std::filesystem::exists(m_ActiveScenePath)) {
        LoadSceneFile(m_ActiveScenePath);
        EditorLog::Add("[INFO] Active scene restarted: " + m_ActiveScenePath);
    } else if (!m_CurrentMapFilePath.empty() && std::filesystem::exists(m_CurrentMapFilePath)) {
        LoadSceneFile(m_CurrentMapFilePath);
        EditorLog::Add("[INFO] Map restarted: " + m_CurrentMapFilePath);
    } else {
        BuildDemoScene();
        EditorLog::Add("[INFO] Demo scene restarted.");
    }
}

void EditorApp::CenterCamera(bool focusSelection) {
    if (focusSelection && m_SelectedEntity != 0 && m_Scene.GetEntities().count(m_SelectedEntity) &&
        m_Scene.HasComponent<Engine::TransformComponent>(m_SelectedEntity)) {
        auto& tc = m_Scene.GetComponent<Engine::TransformComponent>(m_SelectedEntity);
        m_CameraPos = glm::vec3(tc.Position.x, tc.Position.y, 0.0f);
        m_PanPausedFollow = (m_SelectedEntity != m_PlayerId);
    } else {
        m_CameraPos = glm::vec3(0.0f, -4.0f, 0.0f);
        m_PanPausedFollow = true;
    }
    m_Camera.SetPosition(m_CameraPos);
}

void EditorApp::EnterStandaloneMode() {
    m_EditorMode = false;
    Engine::SceneSerializer::Save(m_Scene, "assets/scenes/active_run.json");
    m_ActiveScenePath = "assets/scenes/active_run.json";
    m_IsPlaying = true;
    m_PanPausedFollow = false;
    EditorLog::Add("[INFO] Standalone game mode");
}

void EditorApp::RebuildRigidBody(uint32_t id) {
    if (!m_Physics || !m_Scene.HasComponent<Engine::RigidBodyComponent>(id) ||
        !m_Scene.HasComponent<Engine::TransformComponent>(id)) return;
    auto& rb = m_Scene.GetComponent<Engine::RigidBodyComponent>(id);
    auto& tc = m_Scene.GetComponent<Engine::TransformComponent>(id);
    if (rb.Initialized && b2Body_IsValid(rb.BodyId)) {
        b2DestroyBody(rb.BodyId);
    }
    bool lockRot = m_Scene.HasComponent<Engine::NativeScriptComponent>(id);
    rb.BodyId = m_Physics->CreateBody(
        rb.Type, tc.Position, rb.HalfSize, rb.Density, rb.Friction,
        glm::radians(tc.Rotation), lockRot);
    rb.Initialized = true;
}

uint32_t EditorApp::CreatePlatformAt(glm::vec2 pos) {
    auto e = m_Scene.CreateEntity("Platform");
    e.GetComponent<Engine::TransformComponent>().Position = pos;
    e.GetComponent<Engine::TransformComponent>().Scale = {6.0f, 0.6f};
    e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{0.5f, 0.5f, 0.55f, 1.0f}});
    e.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
        Engine::BodyType::Static, {}, {3.0f, 0.3f}, 0.0f, 0.3f, false});
    RebuildRigidBody(e.GetID());
    m_SelectedEntity = e.GetID();
    EditorLog::Add("[INFO] Created static platform.");
    return e.GetID();
}

uint32_t EditorApp::CreateCrateAt(glm::vec2 pos) {
    auto e = m_Scene.CreateEntity("Crate");
    e.GetComponent<Engine::TransformComponent>().Position = pos;
    e.GetComponent<Engine::TransformComponent>().Scale = {0.9f, 0.9f};
    e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{1.0f, 1.0f, 1.0f, 1.0f}, m_CrateTex.get()});
    e.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
        Engine::BodyType::Dynamic, {}, {0.45f, 0.45f}, 0.5f, 0.4f, false});
    RebuildRigidBody(e.GetID());
    m_SelectedEntity = e.GetID();
    EditorLog::Add("[INFO] Created wooden crate.");
    return e.GetID();
}

uint32_t EditorApp::CreateCoinAt(glm::vec2 pos) {
    auto e = m_Scene.CreateEntity("Coin");
    e.GetComponent<Engine::TransformComponent>().Position = pos;
    e.GetComponent<Engine::TransformComponent>().Scale = {0.8f, 0.8f};
    e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{1.0f, 1.0f, 1.0f, 1.0f}, m_CoinTex.get()});
    auto& cc = e.AddComponent<Engine::CollectibleComponent>();
    cc.BaseY = pos.y;
    m_GameState.TotalCoins = Engine::GameSystems::CountCollectibles(m_Scene);
    m_SelectedEntity = e.GetID();
    EditorLog::Add("[INFO] Created collectible coin.");
    return e.GetID();
}

uint32_t EditorApp::CreateSpriteAt(glm::vec2 pos) {
    auto e = m_Scene.CreateEntity("New Sprite");
    e.GetComponent<Engine::TransformComponent>().Position = pos;
    e.GetComponent<Engine::TransformComponent>().Scale = {1.5f, 1.5f};
    e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{0.2f, 0.7f, 1.0f, 1.0f}});
    m_SelectedEntity = e.GetID();
    EditorLog::Add("[INFO] Created sprite box.");
    return e.GetID();
}

void EditorApp::DeleteSelectedEntity() {
    if (m_SelectedEntity != 0 && m_Scene.GetEntities().count(m_SelectedEntity)) {
        std::string name = m_Scene.HasComponent<Engine::TagComponent>(m_SelectedEntity)
            ? m_Scene.GetComponent<Engine::TagComponent>(m_SelectedEntity).Name : "Entity";
        if (m_SelectedEntity == m_PlayerId) m_PlayerId = 0;
        m_Scene.DestroyEntity(Engine::Entity(m_SelectedEntity, &m_Scene));
        m_GameState.TotalCoins = Engine::GameSystems::CountCollectibles(m_Scene);
        m_SelectedEntity = 0;
        EditorLog::Add("[INFO] Deleted entity: " + name);
    }
}

uint32_t EditorApp::CloneEntityTo(uint32_t srcId, glm::vec2 targetPos, const std::string& suffix) {
    if (srcId == 0 || !m_Scene.GetEntities().count(srcId) ||
        !m_Scene.HasComponent<Engine::TransformComponent>(srcId)) return 0;

    std::string origTag = m_Scene.HasComponent<Engine::TagComponent>(srcId)
        ? m_Scene.GetComponent<Engine::TagComponent>(srcId).Name : "Entity";
    auto clone = m_Scene.CreateEntity(origTag + suffix);
    auto& srcTc = m_Scene.GetComponent<Engine::TransformComponent>(srcId);
    auto& cloneTc = clone.GetComponent<Engine::TransformComponent>();
    cloneTc.Position = targetPos;
    cloneTc.Scale    = srcTc.Scale;
    cloneTc.Rotation = srcTc.Rotation;

    if (m_Scene.HasComponent<Engine::SpriteComponent>(srcId)) {
        auto& srcSp = m_Scene.GetComponent<Engine::SpriteComponent>(srcId);
        clone.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{srcSp.Color, srcSp.Texture});
    }
    if (m_Scene.HasComponent<Engine::RigidBodyComponent>(srcId)) {
        auto& srcRb = m_Scene.GetComponent<Engine::RigidBodyComponent>(srcId);
        clone.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
            srcRb.Type, {}, srcRb.HalfSize, srcRb.Density, srcRb.Friction, false});
        RebuildRigidBody(clone.GetID());
    }
    if (m_Scene.HasComponent<Engine::CollectibleComponent>(srcId)) {
        auto& srcCc = m_Scene.GetComponent<Engine::CollectibleComponent>(srcId);
        auto& cloneCc = clone.AddComponent<Engine::CollectibleComponent>();
        cloneCc.ScoreValue = srcCc.ScoreValue;
        cloneCc.BaseY = cloneTc.Position.y;
        m_GameState.TotalCoins = Engine::GameSystems::CountCollectibles(m_Scene);
    }
    m_SelectedEntity = clone.GetID();
    EditorLog::Add("[INFO] Cloned '" + origTag + "' -> '" + origTag + suffix + "'");
    return clone.GetID();
}

uint32_t EditorApp::DuplicateEntity(uint32_t srcId, glm::vec2 offset) {
    if (srcId == 0 || !m_Scene.HasComponent<Engine::TransformComponent>(srcId)) return 0;
    return CloneEntityTo(srcId, m_Scene.GetComponent<Engine::TransformComponent>(srcId).Position + offset, " (Copy)");
}

uint32_t EditorApp::DuplicateEntitySymmetrically(uint32_t srcId, bool mirrorX, bool mirrorY) {
    if (srcId == 0 || !m_Scene.HasComponent<Engine::TransformComponent>(srcId)) return 0;
    auto pos = m_Scene.GetComponent<Engine::TransformComponent>(srcId).Position;
    return CloneEntityTo(srcId, {mirrorX ? -pos.x : pos.x, mirrorY ? -pos.y : pos.y},
                         mirrorX ? " [Sym X]" : (mirrorY ? " [Sym Y]" : " [Copy]"));
}

void EditorApp::ProcessEvents() {
    while (const auto event = m_Window->PollEvents()) {
        Engine::Input::ProcessEvent(*event);

        if (m_EditorMode) Engine::ImGuiLayer::ProcessEvent(*event);
        if (event->is<sf::Event::Closed>()) m_Window->Close();

        if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
            // клавиша Esc: возвращает из игры в редактор или снимает выделение объекта в редакторе
            if (key->code == sf::Keyboard::Key::Escape) {
                if (!m_EditorMode) {
                    m_EditorMode = true;
                    m_ActiveScenePath = m_CurrentMapFilePath;
                    EditorLog::Add("[INFO] Returned to Editor mode");
                } else if (!Engine::ImGuiLayer::WantCaptureKeyboard()) {
                    m_SelectedEntity = 0;
                    m_IsDraggingEntity = false;
                }
            }

            // клавиша F1: переключает между режимом редактора и полноэкранной игрой
            if (key->code == sf::Keyboard::Key::F1) {
                if (m_EditorMode) {
                    EnterStandaloneMode();
                } else {
                    m_EditorMode = true;
                    m_ActiveScenePath = m_CurrentMapFilePath;
                    EditorLog::Add("[INFO] Editor mode ON");
                }
            }

            // клавиша P: ставит физику и игру на паузу или снимает с паузы
            bool isP = (key->code == sf::Keyboard::Key::P || key->scancode == sf::Keyboard::Scan::P);
            if (isP && (!m_EditorMode || !Engine::ImGuiLayer::WantCaptureKeyboard())) {
                m_IsPlaying = !m_IsPlaying;
                if (m_IsPlaying) m_PanPausedFollow = false;
                EditorLog::Add(m_IsPlaying ? "[INFO] Game Playing" : "[INFO] Game Paused");
            }

            // сочетание Ctrl+S: быстрое сохранение текущей карты
            bool isS = (key->code == sf::Keyboard::Key::S || key->scancode == sf::Keyboard::Scan::S);
            if (isS && key->control) {
                if (!m_CurrentMapFilePath.empty()) {
                    SaveMapToFile(m_CurrentMapFilePath);
                } else {
                    m_ShowSaveAsModal = true;
                    snprintf(m_MapNameInputBuf, sizeof(m_MapNameInputBuf), "%s", m_CurrentMapName.c_str());
                }
            }

            // клавиша R: мгновенный рестарт текущего уровня
            bool isR = (key->code == sf::Keyboard::Key::R || key->scancode == sf::Keyboard::Scan::R);
            if (isR && (!m_EditorMode || !Engine::ImGuiLayer::WantCaptureKeyboard())) {
                RestartCurrentLevel();
            }

            // клавиши Delete / Backspace: удаление выбранной сущности в редакторе
            bool isDel = (key->code == sf::Keyboard::Key::Delete || key->code == sf::Keyboard::Key::Backspace);
            if (isDel && m_EditorMode && !Engine::ImGuiLayer::WantCaptureKeyboard()) {
                DeleteSelectedEntity();
            }

            // сочетание Ctrl+D: дублирование выбранной сущности
            bool isD = (key->code == sf::Keyboard::Key::D || key->scancode == sf::Keyboard::Scan::D);
            if (isD && key->control && m_EditorMode && !Engine::ImGuiLayer::WantCaptureKeyboard()) {
                if (m_SelectedEntity != 0) {
                    DuplicateEntity(m_SelectedEntity, {1.0f, 0.0f});
                }
            }

            // сочетание Ctrl+M: зеркальное клонирование сущности по оси X
            bool isM = (key->code == sf::Keyboard::Key::M || key->scancode == sf::Keyboard::Scan::M);
            if (isM && key->control && m_EditorMode && !Engine::ImGuiLayer::WantCaptureKeyboard()) {
                if (m_SelectedEntity != 0) {
                    DuplicateEntitySymmetrically(m_SelectedEntity, true, false);
                }
            }
        }

        // зум колесиком мыши в полноэкранном игровом режиме
        if (!m_EditorMode || !Engine::ImGuiLayer::WantCaptureMouse()) {
            if (const auto* scroll = event->getIf<sf::Event::MouseWheelScrolled>()) {
                m_Zoom += scroll->delta * 0.1f;
                m_Zoom = std::max(0.2f, std::min(m_Zoom, 4.0f));
                m_Camera.SetZoom(m_Zoom);
            }
        }
    }
}

void EditorApp::UpdateSimulation(float dt) {
    // плавный зум клавишами Q (отдалить) и E (приблизить)
    if (!m_EditorMode || !Engine::ImGuiLayer::WantCaptureKeyboard()) {
        if (Engine::Input::IsKeyPressed(sf::Keyboard::Key::E)) {
            m_Zoom = std::min(4.0f, m_Zoom + 1.5f * dt);
            m_Camera.SetZoom(m_Zoom);
        }
        if (Engine::Input::IsKeyPressed(sf::Keyboard::Key::Q)) {
            m_Zoom = std::max(0.2f, m_Zoom - 1.5f * dt);
            m_Camera.SetZoom(m_Zoom);
        }
    }

    // шаг игровой симуляции (выполняется только когда физика не на паузе и игра еще не окончена)
    if (m_IsPlaying && !m_GameState.GameOver) {
        m_GameState.GameTime += dt;

        // прокидываем актуальные указатели на физику и звук внутрь скрипта PlayerController через dynamic_cast
        m_Scene.Each<Engine::NativeScriptComponent>([&](uint32_t, Engine::NativeScriptComponent& nsc) {
            if (auto* pc = dynamic_cast<PlayerController*>(nsc.Instance)) {
                pc->Physics = m_Physics.get();
                pc->Audio = &m_Audio;
                pc->PanPausedFollow = m_EditorMode ? &m_PanPausedFollow : nullptr;
            }
        });

        m_Scene.OnUpdate(dt, *m_Physics);
        Engine::GameSystems::UpdateCollectibles(m_Scene, dt);
        Engine::GameSystems::CheckCollection(m_Scene, m_PlayerId, m_GameState, &m_Audio);

        // проверка победы: все монеты на карте собраны
        if (m_GameState.TotalCoins > 0 && m_GameState.Collected >= m_GameState.TotalCoins && !m_GameState.GameOver) {
            m_GameState.GameOver = true;
            m_GameState.Won = true;
            EditorLog::Add("[INFO] Congratulations! You collected all coins and won! Press R to play again.");
        }

        // проверка поражения: игрок упал ниже нижней линии красной рамки мира
        if (m_PlayerId != 0 && m_Scene.GetEntities().count(m_PlayerId) &&
            m_Scene.HasComponent<Engine::TransformComponent>(m_PlayerId)) {
            auto& ptc = m_Scene.GetComponent<Engine::TransformComponent>(m_PlayerId);
            if (ptc.Position.y < m_OuterBoundsY.x) {
                m_GameState.GameOver = true;
                m_GameState.Won = false;
                EditorLog::Add("[INFO] Player fell out of world bounds! Game Over. Press R to restart.");
            }
        }
    }

    // плавное подтягивание позиции камеры к позиции игрока (интерполяция со скоростью 5.0 * dt)
    bool shouldTrackPlayer = (!m_EditorMode) ||
                             (m_CameraFollowPlayer && !m_PanPausedFollow && !m_IsDraggingEntity && !m_IsPanningCamera);
    if (shouldTrackPlayer && m_PlayerId != 0 && m_Scene.GetEntities().count(m_PlayerId) &&
        m_Scene.HasComponent<Engine::TransformComponent>(m_PlayerId)) {
        auto& ptc = m_Scene.GetComponent<Engine::TransformComponent>(m_PlayerId);
        m_CameraPos.x += (ptc.Position.x - m_CameraPos.x) * 5.0f * dt;
        m_CameraPos.y += (ptc.Position.y - m_CameraPos.y) * 5.0f * dt;
        m_Camera.SetPosition(m_CameraPos);
    }
}

void EditorApp::RenderScene() {
    // выбираем цель рендеринга: в редакторе рисуем в закадровую текстуру m_SceneFB, а в режиме игры сразу на все окно
    if (m_EditorMode) {
        m_SceneFB->Bind();
    } else {
        auto sz = m_Window->GetNativeWindow().getSize();
        if (sz.x > 0 && sz.y > 0) {
            glViewport(0, 0, (int)sz.x, (int)sz.y);
            float a = (float)sz.x / (float)sz.y;
            m_Camera.SetProjection(-m_CamH * a, m_CamH * a, -m_CamH, m_CamH);
        }
    }

    // очищаем цветовой буфер и буфер глубины OpenGL фоновым цветом и рисуем все спрайты сцены
    glClearColor(m_BgColor.r, m_BgColor.g, m_BgColor.b, m_BgColor.a);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    Engine::Renderer2D::ResetStats();
    m_Scene.OnRender(m_Camera);

    // вторым пакетным проходом рисуем вспомогательные оси координат и красную рамку границ уровня
    if (m_ShowWorldBounds || m_ShowCoordAxes) {
        Engine::Renderer2D::BeginScene(m_Camera);

        auto drawRectFrame = [&](const glm::vec2& minP, const glm::vec2& maxP, float thick, const glm::vec4& color) {
            float w = maxP.x - minP.x;
            float h = maxP.y - minP.y;
            float midX = (minP.x + maxP.x) * 0.5f;
            float midY = (minP.y + maxP.y) * 0.5f;

            // 4 длинные стороны прямоугольной рамки
            Engine::Renderer2D::DrawQuad({midX, minP.y}, {w + thick, thick}, color);
            Engine::Renderer2D::DrawQuad({midX, maxP.y}, {w + thick, thick}, color);
            Engine::Renderer2D::DrawQuad({minP.x, midY}, {thick, h + thick}, color);
            Engine::Renderer2D::DrawQuad({maxP.x, midY}, {thick, h + thick}, color);

            // квадратики по углам для аккуратного соединения линий
            float cThick = thick * 2.0f;
            Engine::Renderer2D::DrawQuad({minP.x, minP.y}, {cThick, cThick}, color);
            Engine::Renderer2D::DrawQuad({maxP.x, minP.y}, {cThick, cThick}, color);
            Engine::Renderer2D::DrawQuad({minP.x, maxP.y}, {cThick, cThick}, color);
            Engine::Renderer2D::DrawQuad({maxP.x, maxP.y}, {cThick, cThick}, color);
        };

        // центральные оси координат (X = 0 и Y = 0) с желтой точкой в начале координат
        if (m_ShowCoordAxes) {
            float axisThick = std::max(0.08f, m_FrameThickness * 0.35f);
            float maxX = m_OuterBoundsX.y;
            float minX = m_OuterBoundsX.x;
            float maxY = m_OuterBoundsY.y;
            float minY = m_OuterBoundsY.x;
            Engine::Renderer2D::DrawQuad({(minX + maxX) * 0.5f, 0.0f}, {maxX - minX, axisThick}, m_AxesColor);
            Engine::Renderer2D::DrawQuad({0.0f, (minY + maxY) * 0.5f}, {axisThick, maxY - minY}, m_AxesColor);
            Engine::Renderer2D::DrawQuad({0.0f, 0.0f}, {axisThick * 3.5f, axisThick * 3.5f}, {1.0f, 1.0f, 0.2f, 0.9f});
        }

        // внешняя красная рамка игрового мира
        if (m_ShowWorldBounds) {
            drawRectFrame(
                {m_OuterBoundsX.x, m_OuterBoundsY.x},
                {m_OuterBoundsX.y, m_OuterBoundsY.y},
                m_FrameThickness,
                m_OuterFrameColor
            );
        }

        Engine::Renderer2D::EndScene();
    }

    if (m_EditorMode) m_SceneFB->Unbind();
}

void EditorApp::RenderStandaloneHUD() {
    Engine::ImGuiLayer::Begin();

    ImGui::SetNextWindowPos(ImVec2(14, 14));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.07f, 0.08f, 0.11f, 0.82f));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(14.0f, 10.0f));
    ImGui::Begin("##HUD", nullptr,
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing |
        ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoSavedSettings);
    ImGui::TextColored(ImVec4(0.45f, 0.82f, 1.0f, 1.0f), "MAP: %s", m_CurrentMapName.c_str());
    ImGui::Separator();
    ImGui::TextColored(ImVec4(1.0f, 0.88f, 0.25f, 1.0f), "COINS: %d / %d", m_GameState.Collected, m_GameState.TotalCoins);
    ImGui::Text("SCORE: %d   |   TIME: %.1fs", m_GameState.Score, m_GameState.GameTime);
    ImGui::Spacing();
    ImGui::TextDisabled("P: Pause  |  R: Restart  |  Q/E: Zoom  |  Esc/F1: Editor");
    ImGui::End();
    ImGui::PopStyleVar();
    ImGui::PopStyleColor();

    // плашка PAUSED ровно по центру экрана
    if (!m_IsPlaying && !m_GameState.GameOver) {
        auto sz = m_Window->GetNativeWindow().getSize();
        ImGui::SetNextWindowPos(ImVec2(sz.x * 0.5f, sz.y * 0.5f), 0, ImVec2(0.5f, 0.5f));
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(32.0f, 18.0f));
        ImGui::Begin("##PauseOverlay", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.85f, 0.2f, 1.0f));
        ImGui::SetWindowFontScale(3.6f);
        ImGui::Text("PAUSED");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleColor();
        ImGui::End();
        ImGui::PopStyleVar();
    }

    // всплывающее окно победы или поражения в игровом режиме
    if (m_GameState.GameOver) {
        auto sz = m_Window->GetNativeWindow().getSize();
        ImGui::SetNextWindowPos(ImVec2(sz.x * 0.5f, sz.y * 0.4f), 0, ImVec2(0.5f, 0.5f));
        ImGui::Begin("##GameOver", nullptr,
            ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoFocusOnAppearing |
            ImGuiWindowFlags_NoBringToFrontOnFocus);
        ImGui::PushStyleColor(ImGuiCol_Text, m_GameState.Won ?
            ImVec4(0.2f, 1.0f, 0.2f, 1.0f) : ImVec4(1.0f, 0.3f, 0.3f, 1.0f));
        ImGui::SetWindowFontScale(2.0f);
        ImGui::Text("%s", m_GameState.Won ? "YOU WIN!" : "GAME OVER");
        ImGui::SetWindowFontScale(1.0f);
        ImGui::PopStyleColor();
        ImGui::Text("Score: %d  Time: %.1fs", m_GameState.Score, m_GameState.GameTime);
        ImGui::Text("Press R to restart");
        ImGui::End();
    }

    Engine::ImGuiLayer::End();
}

void EditorApp::RenderEditorUI(float dt, const Engine::RenderStats& stats) {
    auto winSz = m_Window->GetNativeWindow().getSize();
    glViewport(0, 0, (int)winSz.x, (int)winSz.y);
    glClearColor(0.08f, 0.08f, 0.10f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    Engine::ImGuiLayer::Begin();

    RenderMainMenuBar();

    // вычисляем размеры и координаты 5 неподвижных панелей редактора в процентах от рабочей области окна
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

    RenderViewportPanel(dt, workPos.x + pad + hierW + pad, topY, viewW, topH, staticWindowFlags);
    RenderControlsPanel(dt, stats, workPos.x + pad + hierW + pad + viewW + pad, topY, ctrlW, topH, staticWindowFlags);
    RenderHierarchyPanel(workPos.x + pad, topY, hierW, topH, staticWindowFlags);
    RenderPropertiesPanel(workPos.x + pad + consW + pad, botY, propW, botH, staticWindowFlags);
    RenderConsolePanel(workPos.x + pad, botY, consW, botH, staticWindowFlags);
    RenderMapModals(workPos, workSize, staticWindowFlags);

    Engine::ImGuiLayer::End();
}

void EditorApp::Run() {
    auto lastTime = std::chrono::high_resolution_clock::now();

    // главный игровой цикл приложения (крутится каждый кадр, пока открыто окно)
    while (m_Window->IsOpen()) {
        // вычисляем время кадра dt в секундах и ограничиваем сверху 0.05с, чтобы физика не ломалась при рывках
        auto now = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        if (dt > 0.05f) dt = 0.05f;

        ProcessEvents();
        UpdateSimulation(dt);
        RenderScene();

        auto stats = Engine::Renderer2D::GetStats();
        if (!m_EditorMode) {
            RenderStandaloneHUD();
        } else {
            RenderEditorUI(dt, stats);
        }

        // меняем буферы кадра окна SFML, выводя нарисованную картинку на монитор
        m_Window->OnUpdate();
    }
}
