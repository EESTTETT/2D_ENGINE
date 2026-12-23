#pragma once

#include "engine/Engine.hpp"
#include "engine/ecs/GameSystems.hpp"

#include <imgui.h>
#include <glm/glm.hpp>

#include <cstdint>
#include <memory>
#include <string>

// главный класс приложения-редактора и игрового режима
class EditorApp {
public:
    EditorApp();
    ~EditorApp();

    EditorApp(const EditorApp&) = delete;
    EditorApp& operator=(const EditorApp&) = delete;

    // запускает главный цикл приложения
    void Run();

private:
    // загрузка, сохранение и перезапуск сцен
    void BindLoadedScene();
    void BuildDemoScene();
    void SaveMapToFile(const std::string& path);
    void LoadSceneFile(const std::string& path);
    void RestartCurrentLevel();
    void CenterCamera(bool focusSelection = true);
    void EnterStandaloneMode();

    // создание, клонирование и удаление сущностей
    void     RebuildRigidBody(uint32_t id);
    uint32_t CreatePlatformAt(glm::vec2 pos);
    uint32_t CreateCrateAt(glm::vec2 pos);
    uint32_t CreateCoinAt(glm::vec2 pos);
    uint32_t CreateSpriteAt(glm::vec2 pos);
    void     DeleteSelectedEntity();
    uint32_t CloneEntityTo(uint32_t srcId, glm::vec2 targetPos, const std::string& suffix);
    uint32_t DuplicateEntity(uint32_t srcId, glm::vec2 offset = {1.0f, 0.0f});
    uint32_t DuplicateEntitySymmetrically(uint32_t srcId, bool mirrorX, bool mirrorY);

    // этапы одного кадра
    void ProcessEvents();
    void UpdateSimulation(float dt);
    void RenderScene();
    void RenderStandaloneHUD();
    void RenderEditorUI(float dt, const Engine::RenderStats& stats);

    // панели интерфейса редактора (реализованы в EditorViewport.cpp и EditorPanels.cpp)
    void RenderMainMenuBar();
    void RenderViewportPanel(float dt, float x, float y, float w, float h, ImGuiWindowFlags flags);
    void RenderControlsPanel(float dt, const Engine::RenderStats& stats, float x, float y, float w, float h, ImGuiWindowFlags flags);
    void RenderHierarchyPanel(float x, float y, float w, float h, ImGuiWindowFlags flags);
    void RenderPropertiesPanel(float x, float y, float w, float h, ImGuiWindowFlags flags);
    void RenderConsolePanel(float x, float y, float w, float h, ImGuiWindowFlags flags);
    void RenderMapModals(const ImVec2& workPos, const ImVec2& workSize, ImGuiWindowFlags flags);

    // подсистемы и ресурсы движка
    std::unique_ptr<Engine::Window>       m_Window;
    std::unique_ptr<Engine::Framebuffer>  m_SceneFB;
    float                                 m_CamH = 12.0f;
    Engine::Camera2D                      m_Camera;
    std::unique_ptr<Engine::PhysicsWorld> m_Physics;
    std::unique_ptr<Engine::Texture2D>    m_CrateTex;
    std::unique_ptr<Engine::Texture2D>    m_CoinTex;
    Engine::AudioManager                  m_Audio;

    // сцена и состояние игры
    Engine::Scene     m_Scene;
    Engine::GameState m_GameState;
    glm::vec3         m_CameraPos{0.0f};
    float             m_Zoom           = 1.0f;
    bool              m_IsPlaying      = false;
    bool              m_EditorMode     = true;
    uint32_t          m_SelectedEntity = 0;
    uint32_t          m_PlayerId       = 0;
    glm::vec4         m_BgColor        = {0.12f, 0.12f, 0.18f, 1.0f};

    // настройки красной рамки границ уровня и центральных осей координат
    bool      m_ShowWorldBounds = true;
    bool      m_ShowCoordAxes   = true;
    glm::vec2 m_OuterBoundsX    = {-50.0f, 50.0f};
    glm::vec2 m_OuterBoundsY    = {-40.0f, 40.0f};
    float     m_FrameThickness  = 0.35f;
    glm::vec4 m_OuterFrameColor = {1.0f, 0.2f, 0.2f, 0.9f};
    glm::vec4 m_AxesColor       = {1.0f, 1.0f, 1.0f, 0.25f};

    // состояние менеджера карт и модальных окон
    std::string m_CurrentMapFilePath     = "";
    std::string m_CurrentMapName         = "Demo Map (12 Coins)";
    std::string m_ActiveScenePath        = "";
    bool        m_ShowSaveAsModal        = false;
    bool        m_ShowRenameModal        = false;
    bool        m_ShowDeleteConfirmModal = false;
    bool        m_ShowMapsManagerWindow  = false;
    char        m_MapNameInputBuf[128]   = "MyNewMap";
    char        m_RenameMapInputBuf[128] = "";
    std::string m_MapTargetForAction     = "";
    int         m_SelectedMapIndex       = 0;

    // состояние интерактивного редактирования во вьюпорте
    bool      m_IsDraggingEntity    = false;
    bool      m_IsPanningCamera     = false;
    bool      m_CameraFollowPlayer  = true;
    bool      m_PanPausedFollow     = false;
    glm::vec2 m_DragOffset          = {0.0f, 0.0f};
    bool      m_SnapToGrid          = false;
    float     m_GridSize            = 0.5f;
    bool      m_ShowSymmetryPreview = true;
    glm::vec2 m_RmbSpawnWorldPos    = {0.0f, 0.0f};
};
