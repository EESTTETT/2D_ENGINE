#include "EditorApp.hpp"
#include "EditorLog.hpp"
#include "MapManager.hpp"
#include "PlayerController.hpp"

#include <cstdio>
#include <cstring>
#include <filesystem>

void EditorApp::RenderMainMenuBar() {
    if (!ImGui::BeginMainMenuBar()) return;

    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("New Map (Clear Scene)")) {
            auto ids = m_Scene.GetEntities();
            for (uint32_t id : ids) m_Scene.DestroyEntity(Engine::Entity(id, &m_Scene));
            m_GameState.Reset();
            m_Physics = std::make_unique<Engine::PhysicsWorld>(glm::vec2{0.0f, -20.0f});
            m_CameraPos = glm::vec3(0.0f, -4.0f, 0.0f);
            m_Camera.SetPosition(m_CameraPos);

            auto g = m_Scene.CreateEntity("Ground");
            g.GetComponent<Engine::TransformComponent>().Position = {0.0f, -10.0f};
            g.GetComponent<Engine::TransformComponent>().Scale = {40.0f, 2.0f};
            g.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{0.3f, 0.65f, 0.3f, 1.0f}});
            g.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
                Engine::BodyType::Static, {}, {20.0f, 1.0f}, 0, 0.3f, false});

            auto pl = m_Scene.CreateEntity("Player");
            pl.GetComponent<Engine::TransformComponent>().Position = {0.0f, -8.0f};
            pl.GetComponent<Engine::TransformComponent>().Scale = {1.0f, 1.0f};
            pl.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{1.0f, 0.85f, 0.1f, 1.0f}});
            pl.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
                Engine::BodyType::Dynamic, {}, {0.5f, 0.5f}, 1.0f, 0.5f, false});
            pl.AddComponent<Engine::NativeScriptComponent>().Bind<PlayerController>();
            m_PlayerId = pl.GetID();
            m_SelectedEntity = pl.GetID();
            m_ActiveScenePath = "";
            m_CurrentMapFilePath = "";
            m_CurrentMapName = "Untitled";
            m_IsPlaying = false;
            EditorLog::Add("[INFO] New empty map created. Physics paused for editing (Press Play or P to simulate).");
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Save Map", "Ctrl+S")) {
            if (!m_CurrentMapFilePath.empty()) {
                SaveMapToFile(m_CurrentMapFilePath);
            } else {
                m_ShowSaveAsModal = true;
                snprintf(m_MapNameInputBuf, sizeof(m_MapNameInputBuf), "%s", m_CurrentMapName.c_str());
            }
        }
        if (ImGui::MenuItem("Save Map As...")) {
            m_ShowSaveAsModal = true;
            snprintf(m_MapNameInputBuf, sizeof(m_MapNameInputBuf), "%s", m_CurrentMapName.c_str());
        }

        if (ImGui::BeginMenu("Load Map")) {
            auto mapsList = ScanAvailableMaps();
            if (mapsList.empty()) {
                ImGui::TextDisabled("No maps found in assets/scenes/");
            } else {
                for (const auto& m : mapsList) {
                    bool isCur = (!m_CurrentMapFilePath.empty() && m.FullPath == m_CurrentMapFilePath);
                    std::string label = m.Name + (isCur ? "  [Active]" : "");
                    if (ImGui::MenuItem(label.c_str(), nullptr, isCur)) {
                        LoadSceneFile(m.FullPath);
                    }
                }
            }
            ImGui::EndMenu();
        }

        if (ImGui::MenuItem("Maps Manager...")) {
            m_ShowMapsManagerWindow = true;
        }

        ImGui::Separator();
        if (ImGui::MenuItem("Reset to Demo Map (12 Coins)")) {
            m_ActiveScenePath = "";
            BuildDemoScene();
            EditorLog::Add("[INFO] Reset to default demo map.");
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Exit")) m_Window->Close();
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Entity")) {
        if (ImGui::MenuItem("Create Platform")) CreatePlatformAt({m_CameraPos.x, m_CameraPos.y});
        if (ImGui::MenuItem("Create Crate"))    CreateCrateAt({m_CameraPos.x, m_CameraPos.y + 1.0f});
        if (ImGui::MenuItem("Create Coin"))     CreateCoinAt({m_CameraPos.x, m_CameraPos.y + 1.0f});
        if (ImGui::MenuItem("Create Sprite (Box)")) CreateSpriteAt({m_CameraPos.x, m_CameraPos.y});
        if (ImGui::MenuItem("Create Empty Entity")) {
            m_SelectedEntity = m_Scene.CreateEntity("Empty Entity").GetID();
            EditorLog::Add("[INFO] Created empty entity.");
        }
        ImGui::Separator();
        if (m_SelectedEntity != 0 && m_Scene.GetEntities().count(m_SelectedEntity)) {
            if (ImGui::MenuItem("Duplicate Selected", "Ctrl+D"))        DuplicateEntity(m_SelectedEntity, {1.0f, 0.0f});
            if (ImGui::MenuItem("Mirror Selected across X", "Ctrl+M"))  DuplicateEntitySymmetrically(m_SelectedEntity, true, false);
            if (ImGui::MenuItem("Mirror Selected across Y"))            DuplicateEntitySymmetrically(m_SelectedEntity, false, true);
            ImGui::Separator();
            if (ImGui::MenuItem("Delete Selected", "Del"))              DeleteSelectedEntity();
        } else {
            ImGui::TextDisabled("Select an entity for actions");
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Mode")) {
        if (ImGui::MenuItem("Standalone Game (F1)")) {
            EnterStandaloneMode();
        }
        ImGui::Separator();
        if (ImGui::MenuItem(m_IsPlaying ? "Pause Physics (P)" : "Play Physics (P)")) {
            m_IsPlaying = !m_IsPlaying;
            if (m_IsPlaying) m_PanPausedFollow = false;
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("View")) {
        if (ImGui::MenuItem("Center View on Scene (F)")) {
            CenterCamera(false);
        }
        if (ImGui::MenuItem("Track Player Camera", nullptr, &m_CameraFollowPlayer)) {
            if (m_CameraFollowPlayer) m_PanPausedFollow = false;
        }
        ImGui::EndMenu();
    }

    ImGui::EndMainMenuBar();
}

void EditorApp::RenderControlsPanel(float dt, const Engine::RenderStats& stats, float x, float y, float w, float h, ImGuiWindowFlags flags) {
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
    ImGui::Begin("Controls", nullptr, flags);
    {
        ImGui::Text("Score: %d  |  Coins: %d/%d  |  Time: %.1fs",
                    m_GameState.Score, m_GameState.Collected, m_GameState.TotalCoins, m_GameState.GameTime);
        if (m_GameState.Won) ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.2f, 1.0f), "YOU WIN!");
        if (m_GameState.GameOver && !m_GameState.Won) ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "GAME OVER!");
        if (ImGui::Button("Restart Level (R)")) RestartCurrentLevel();

        ImGui::Separator();
        ImGui::ColorEdit4("Background", &m_BgColor.r);
        if (ImGui::SliderFloat("Zoom (Q/E)", &m_Zoom, 0.2f, 4.0f)) m_Camera.SetZoom(m_Zoom);
        ImGui::SameLine();
        if (ImGui::Button("1:1")) { m_Zoom = 1.0f; m_Camera.SetZoom(m_Zoom); }

        ImGui::Separator();
        if (ImGui::CollapsingHeader("World Bounds (Red Frame)", ImGuiTreeNodeFlags_DefaultOpen)) {
            ImGui::Checkbox("Show Frame", &m_ShowWorldBounds);
            ImGui::SameLine();
            ImGui::Checkbox("Show Axes (0, 0)", &m_ShowCoordAxes);
            if (m_ShowWorldBounds) {
                float halfW = (m_OuterBoundsX.y - m_OuterBoundsX.x) * 0.5f;
                float halfH = (m_OuterBoundsY.y - m_OuterBoundsY.x) * 0.5f;
                if (ImGui::SliderFloat("Width X", &halfW, 10.0f, 150.0f, "+/- %.0f"))
                    m_OuterBoundsX = {-halfW, halfW};
                if (ImGui::SliderFloat("Height Y", &halfH, 10.0f, 120.0f, "+/- %.0f"))
                    m_OuterBoundsY = {-halfH, halfH};
            }
        }

        ImGui::Separator();
        ImGui::TextDisabled("FPS: %.0f  |  Draws: %u  |  Quads: %u  |  Entities: %zu",
                            1.0f / dt, stats.DrawCalls, stats.QuadCount, m_Scene.GetEntityCount());
    }
    ImGui::End();
}

void EditorApp::RenderHierarchyPanel(float x, float y, float w, float h, ImGuiWindowFlags flags) {
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
    ImGui::Begin("Scene Hierarchy", nullptr, flags);
    {
        ImGui::Text("Entities (%zu)", m_Scene.GetEntityCount());
        ImGui::Separator();

        if (ImGui::Button("+ Platform")) CreatePlatformAt({m_CameraPos.x, m_CameraPos.y});
        ImGui::SameLine();
        if (ImGui::Button("+ Crate"))    CreateCrateAt({m_CameraPos.x, m_CameraPos.y + 1.0f});
        ImGui::SameLine();
        if (ImGui::Button("+ Coin"))     CreateCoinAt({m_CameraPos.x, m_CameraPos.y + 1.0f});
        ImGui::SameLine();
        if (ImGui::Button("+ Sprite"))   CreateSpriteAt({m_CameraPos.x, m_CameraPos.y});

        ImGui::Separator();
        ImGui::BeginChild("HierarchyList");
        for (uint32_t id : m_Scene.GetEntities()) {
            auto& tag = m_Scene.GetComponent<Engine::TagComponent>(id);
            ImGuiTreeNodeFlags f = ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_NoTreePushOnOpen;
            if (m_SelectedEntity == id) f |= ImGuiTreeNodeFlags_Selected;

            const char* ico = "[E] ";
            ImVec4 col = ImVec4(0.75f, 0.78f, 0.85f, 1.0f);
            if (m_Scene.HasComponent<Engine::NativeScriptComponent>(id)) {
                ico = "[S] "; col = ImVec4(1.0f, 0.86f, 0.28f, 1.0f);
            } else if (m_Scene.HasComponent<Engine::CollectibleComponent>(id)) {
                ico = "[C] "; col = ImVec4(1.0f, 0.72f, 0.22f, 1.0f);
            } else if (m_Scene.HasComponent<Engine::RigidBodyComponent>(id)) {
                ico = "[P] "; col = ImVec4(0.58f, 0.78f, 0.98f, 1.0f);
            }

            ImGui::PushStyleColor(ImGuiCol_Text, col);
            ImGui::TreeNodeEx((void*)(uintptr_t)id, f, "%s%s", ico, tag.Name.c_str());
            ImGui::PopStyleColor();

            if (ImGui::IsItemClicked()) m_SelectedEntity = id;
            if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                m_SelectedEntity = id;
                CenterCamera(true);
            }
        }
        ImGui::EndChild();
    }
    ImGui::End();
}

void EditorApp::RenderPropertiesPanel(float x, float y, float w, float h, ImGuiWindowFlags flags) {
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
    ImGui::Begin("Properties", nullptr, flags);
    {
        if (m_SelectedEntity && m_Scene.GetEntities().count(m_SelectedEntity)) {
            auto& tag = m_Scene.GetComponent<Engine::TagComponent>(m_SelectedEntity);
            char buf[128];
            strncpy(buf, tag.Name.c_str(), sizeof(buf));
            buf[127] = 0;
            if (ImGui::InputText("Name", buf, sizeof(buf))) tag.Name = buf;
            ImGui::Separator();

            if (m_Scene.HasComponent<Engine::TransformComponent>(m_SelectedEntity)) {
                if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
                    auto& tc = m_Scene.GetComponent<Engine::TransformComponent>(m_SelectedEntity);
                    if (ImGui::DragFloat2("Position", &tc.Position.x, 0.1f)) {
                        if (m_SelectedEntity == m_PlayerId && m_CameraFollowPlayer) {
                            m_PanPausedFollow = false;
                        }
                        if (m_Scene.HasComponent<Engine::RigidBodyComponent>(m_SelectedEntity)) {
                            auto& rb = m_Scene.GetComponent<Engine::RigidBodyComponent>(m_SelectedEntity);
                            if (rb.Initialized && b2Body_IsValid(rb.BodyId)) {
                                m_Physics->SetTransform(rb.BodyId, tc.Position, glm::radians(tc.Rotation));
                            }
                        }
                        if (m_Scene.HasComponent<Engine::CollectibleComponent>(m_SelectedEntity)) {
                            m_Scene.GetComponent<Engine::CollectibleComponent>(m_SelectedEntity).BaseY = tc.Position.y;
                        }
                    }
                    if (ImGui::DragFloat("Rotation", &tc.Rotation, 1.0f)) {
                        if (m_Scene.HasComponent<Engine::RigidBodyComponent>(m_SelectedEntity)) {
                            auto& rb = m_Scene.GetComponent<Engine::RigidBodyComponent>(m_SelectedEntity);
                            if (rb.Initialized && b2Body_IsValid(rb.BodyId)) {
                                m_Physics->SetTransform(rb.BodyId, tc.Position, glm::radians(tc.Rotation));
                            }
                        }
                    }
                    if (ImGui::DragFloat2("Scale", &tc.Scale.x, 0.05f, 0.01f, 100.0f)) {
                        if (m_Scene.HasComponent<Engine::RigidBodyComponent>(m_SelectedEntity)) {
                            m_Scene.GetComponent<Engine::RigidBodyComponent>(m_SelectedEntity).HalfSize = tc.Scale * 0.5f;
                            RebuildRigidBody(m_SelectedEntity);
                        }
                    }
                }
            }

            if (m_Scene.HasComponent<Engine::SpriteComponent>(m_SelectedEntity)) {
                if (ImGui::CollapsingHeader("Sprite", ImGuiTreeNodeFlags_DefaultOpen)) {
                    auto& sc = m_Scene.GetComponent<Engine::SpriteComponent>(m_SelectedEntity);
                    ImGui::ColorEdit4("Color", &sc.Color.r);
                }
            }

            if (m_Scene.HasComponent<Engine::RigidBodyComponent>(m_SelectedEntity)) {
                if (ImGui::CollapsingHeader("RigidBody (Physics)", ImGuiTreeNodeFlags_DefaultOpen)) {
                    auto& rb = m_Scene.GetComponent<Engine::RigidBodyComponent>(m_SelectedEntity);
                    int typeIdx = (rb.Type == Engine::BodyType::Dynamic) ? 1 : 0;
                    const char* bodyTypes[] = { "Static", "Dynamic" };
                    bool changed = false;
                    if (ImGui::Combo("Body Type", &typeIdx, bodyTypes, 2)) {
                        rb.Type = (typeIdx == 1) ? Engine::BodyType::Dynamic : Engine::BodyType::Static;
                        if (rb.Type == Engine::BodyType::Dynamic && rb.Density <= 0.0f) rb.Density = 1.0f;
                        changed = true;
                    }
                    changed |= ImGui::DragFloat2("Half Size", &rb.HalfSize.x, 0.05f, 0.01f, 100.0f);
                    changed |= ImGui::DragFloat("Density", &rb.Density, 0.1f, 0.0f, 100.0f);
                    changed |= ImGui::DragFloat("Friction", &rb.Friction, 0.05f, 0.0f, 5.0f);
                    if (changed) RebuildRigidBody(m_SelectedEntity);
                }
            }

            if (m_Scene.HasComponent<Engine::CollectibleComponent>(m_SelectedEntity)) {
                if (ImGui::CollapsingHeader("Collectible", ImGuiTreeNodeFlags_DefaultOpen)) {
                    auto& cc = m_Scene.GetComponent<Engine::CollectibleComponent>(m_SelectedEntity);
                    ImGui::DragInt("Score Value", &cc.ScoreValue, 1, 1, 100);
                    ImGui::DragFloat("Bob Speed", &cc.BobSpeed, 0.1f, 0.0f, 10.0f);
                    ImGui::Text("Collected: %s", cc.Collected ? "Yes" : "No");
                }
            }

            if (m_Scene.HasComponent<Engine::NativeScriptComponent>(m_SelectedEntity)) {
                if (ImGui::CollapsingHeader("Script", ImGuiTreeNodeFlags_DefaultOpen)) {
                    auto& nsc = m_Scene.GetComponent<Engine::NativeScriptComponent>(m_SelectedEntity);
                    if (auto* pc = dynamic_cast<PlayerController*>(nsc.Instance)) {
                        ImGui::Text("PlayerController");
                        ImGui::DragFloat("Speed", &pc->MoveSpeed, 0.5f, 1.0f, 30.0f);
                        ImGui::DragFloat("Jump", &pc->JumpImpulse, 0.5f, 1.0f, 30.0f);
                    } else {
                        ImGui::Text("Script active");
                    }
                }
            }

            ImGui::Separator();
            if (ImGui::Button("+ Add Component...")) {
                ImGui::OpenPopup("AddComponentPopup");
            }
            if (ImGui::BeginPopup("AddComponentPopup")) {
                if (!m_Scene.HasComponent<Engine::SpriteComponent>(m_SelectedEntity)) {
                    if (ImGui::MenuItem("Sprite Component (Visible Sprite)")) {
                        m_Scene.AddComponent<Engine::SpriteComponent>(m_SelectedEntity,
                            Engine::SpriteComponent{{0.4f, 0.8f, 0.4f, 1.0f}});
                    }
                }
                if (!m_Scene.HasComponent<Engine::RigidBodyComponent>(m_SelectedEntity)) {
                    if (ImGui::MenuItem("RigidBody Component (Physics)")) {
                        auto& tc = m_Scene.GetComponent<Engine::TransformComponent>(m_SelectedEntity);
                        m_Scene.AddComponent<Engine::RigidBodyComponent>(m_SelectedEntity,
                            Engine::RigidBodyComponent{Engine::BodyType::Dynamic, {}, tc.Scale * 0.5f, 1.0f, 0.4f, false});
                        RebuildRigidBody(m_SelectedEntity);
                    }
                }
                if (!m_Scene.HasComponent<Engine::CollectibleComponent>(m_SelectedEntity)) {
                    if (ImGui::MenuItem("Collectible Component (Coin)")) {
                        auto& cc = m_Scene.AddComponent<Engine::CollectibleComponent>(m_SelectedEntity);
                        cc.BaseY = m_Scene.GetComponent<Engine::TransformComponent>(m_SelectedEntity).Position.y;
                        if (m_Scene.HasComponent<Engine::SpriteComponent>(m_SelectedEntity)) {
                            m_Scene.GetComponent<Engine::SpriteComponent>(m_SelectedEntity).Texture = m_CoinTex.get();
                        }
                        m_GameState.TotalCoins = Engine::GameSystems::CountCollectibles(m_Scene);
                    }
                }
                ImGui::EndPopup();
            }

            ImGui::Separator();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.15f, 0.15f, 1.0f));
            if (ImGui::Button("Delete Entity (Del)", ImVec2(-1, 0))) {
                DeleteSelectedEntity();
            }
            ImGui::PopStyleColor();
        } else {
            ImGui::Text("Select an entity");
        }
    }
    ImGui::End();
}

void EditorApp::RenderConsolePanel(float x, float y, float w, float h, ImGuiWindowFlags flags) {
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
    ImGui::Begin("Console", nullptr, flags);
    {
        if (ImGui::Button("Clear")) EditorLog::Clear();
        ImGui::Separator();
        ImGui::BeginChild("S");
        for (const auto& m : EditorLog::GetEntries()) {
            ImVec4 c = {0.72f, 0.78f, 0.88f, 1.0f};
            if (m.find("[ERROR]") != std::string::npos)     c = {1.0f, 0.38f, 0.38f, 1.0f};
            else if (m.find("[WARN]") != std::string::npos) c = {1.0f, 0.82f, 0.28f, 1.0f};
            ImGui::PushStyleColor(ImGuiCol_Text, c);
            ImGui::TextUnformatted(m.c_str());
            ImGui::PopStyleColor();
        }
        if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1.0f);
        ImGui::EndChild();
    }
    ImGui::End();
}

void EditorApp::RenderMapModals(const ImVec2& workPos, const ImVec2& workSize, ImGuiWindowFlags flags) {
    // всплывающее окно Maps Manager
    if (m_ShowMapsManagerWindow) {
        ImGui::SetNextWindowPos(ImVec2(workPos.x + workSize.x * 0.5f, workPos.y + workSize.y * 0.5f),
                                ImGuiCond_Always, ImVec2(0.5f, 0.5f));
        ImGui::SetNextWindowSize(ImVec2(520, 360), ImGuiCond_Always);
        if (ImGui::Begin("Maps Manager", &m_ShowMapsManagerWindow, flags)) {
            auto availableMaps = ScanAvailableMaps();

            ImGui::Text("Saved Maps in 'assets/scenes/': %zu", availableMaps.size());
            ImGui::Separator();

            ImGui::BeginChild("MapListPane", ImVec2(240, 220), true);
            if (m_SelectedMapIndex >= (int)availableMaps.size()) m_SelectedMapIndex = (int)availableMaps.size() - 1;
            if (m_SelectedMapIndex < 0 && !availableMaps.empty()) m_SelectedMapIndex = 0;

            for (int i = 0; i < (int)availableMaps.size(); ++i) {
                bool isSel = (i == m_SelectedMapIndex);
                bool isCurrent = (!m_CurrentMapFilePath.empty() && availableMaps[i].FullPath == m_CurrentMapFilePath);
                std::string itemText = availableMaps[i].Name + (isCurrent ? "  *" : "");
                if (ImGui::Selectable(itemText.c_str(), isSel)) {
                    m_SelectedMapIndex = i;
                }
                if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(0)) {
                    LoadSceneFile(availableMaps[i].FullPath);
                }
            }
            if (availableMaps.empty()) {
                ImGui::TextDisabled("No maps found.");
            }
            ImGui::EndChild();

            ImGui::SameLine();

            ImGui::BeginChild("MapDetailsPane", ImVec2(0, 220), false);
            if (m_SelectedMapIndex >= 0 && m_SelectedMapIndex < (int)availableMaps.size()) {
                const auto& selMap = availableMaps[m_SelectedMapIndex];
                ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.2f, 1.0f), "Map: %s", selMap.Name.c_str());
                ImGui::Text("File: %s", selMap.Filename.c_str());
                ImGui::Text("Size: %.1f KB", selMap.FileSizeBytes / 1024.0f);
                if (!m_CurrentMapFilePath.empty() && selMap.FullPath == m_CurrentMapFilePath) {
                    ImGui::TextColored(ImVec4(0.3f, 1.0f, 0.3f, 1.0f), "[Currently Loaded]");
                }
                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Spacing();

                if (ImGui::Button("Load Map", ImVec2(120, 26))) {
                    LoadSceneFile(selMap.FullPath);
                }

                ImGui::Spacing();
                if (ImGui::Button("Rename...", ImVec2(120, 26))) {
                    m_MapTargetForAction = selMap.FullPath;
                    snprintf(m_RenameMapInputBuf, sizeof(m_RenameMapInputBuf), "%s", selMap.Name.c_str());
                    m_ShowRenameModal = true;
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
                        EditorLog::Add("[INFO] Map duplicated: " + newPath);
                    } catch (const std::exception& e) {
                        EditorLog::Add(std::string("[ERROR] Failed to duplicate map: ") + e.what());
                    }
                }

                ImGui::Spacing();
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.15f, 0.15f, 1.0f));
                if (ImGui::Button("Delete", ImVec2(120, 26))) {
                    m_MapTargetForAction = selMap.FullPath;
                    m_ShowDeleteConfirmModal = true;
                }
                ImGui::PopStyleColor();
            } else {
                ImGui::TextDisabled("Select a map from the list");
            }
            ImGui::EndChild();

            ImGui::Separator();
            ImGui::Text("Save Current Scene as New Map:");
            static char quickSaveBuf[64] = "MyNewLevel";
            ImGui::SetNextItemWidth(180);
            ImGui::InputText("##QuickSaveName", quickSaveBuf, sizeof(quickSaveBuf));
            ImGui::SameLine();
            if (ImGui::Button("Save As", ImVec2(100, 0))) {
                std::string sName = SanitizeMapName(quickSaveBuf);
                if (!sName.empty()) {
                    SaveMapToFile("assets/scenes/" + sName + ".json");
                }
            }

            ImGui::End();
        }
    }

    // модальное окно Save Map As
    if (m_ShowSaveAsModal) {
        ImGui::OpenPopup("Save Map As##Modal");
    }
    if (ImGui::BeginPopupModal("Save Map As##Modal", &m_ShowSaveAsModal, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Enter map name:");
        ImGui::SetNextItemWidth(260);
        bool enterPressed = ImGui::InputText("##SaveAsName", m_MapNameInputBuf, sizeof(m_MapNameInputBuf),
                                             ImGuiInputTextFlags_EnterReturnsTrue);
        std::string sanitized = SanitizeMapName(m_MapNameInputBuf);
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
                SaveMapToFile(previewPath);
                m_ShowSaveAsModal = false;
                ImGui::CloseCurrentPopup();
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100, 0))) {
            m_ShowSaveAsModal = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // модальное окно Rename Map
    if (m_ShowRenameModal) {
        ImGui::OpenPopup("Rename Map##Modal");
    }
    if (ImGui::BeginPopupModal("Rename Map##Modal", &m_ShowRenameModal, ImGuiWindowFlags_AlwaysAutoResize)) {
        ImGui::Text("Enter new name for map:");
        ImGui::SetNextItemWidth(260);
        bool enterPressed = ImGui::InputText("##RenameInput", m_RenameMapInputBuf, sizeof(m_RenameMapInputBuf),
                                             ImGuiInputTextFlags_EnterReturnsTrue);
        std::string sanitized = SanitizeMapName(m_RenameMapInputBuf);
        std::string newPath = "assets/scenes/" + sanitized + ".json";
        ImGui::TextDisabled("New target: %s", newPath.c_str());

        bool fileConflict = (newPath != m_MapTargetForAction && std::filesystem::exists(newPath));
        if (fileConflict) {
            ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "Error: A map with this name already exists!");
        }
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if ((ImGui::Button("Rename", ImVec2(100, 0)) || enterPressed) && !fileConflict) {
            if (!sanitized.empty() && std::filesystem::exists(m_MapTargetForAction)) {
                try {
                    std::filesystem::rename(m_MapTargetForAction, newPath);
                    EditorLog::Add("[INFO] Map renamed: " + m_MapTargetForAction + " -> " + newPath);
                    if (m_CurrentMapFilePath == m_MapTargetForAction) {
                        m_CurrentMapFilePath = newPath;
                        m_CurrentMapName = sanitized;
                    }
                    if (m_ActiveScenePath == m_MapTargetForAction) {
                        m_ActiveScenePath = newPath;
                    }
                    m_ShowRenameModal = false;
                    ImGui::CloseCurrentPopup();
                } catch (const std::exception& e) {
                    EditorLog::Add(std::string("[ERROR] Failed to rename map: ") + e.what());
                }
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100, 0))) {
            m_ShowRenameModal = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    // модальное окно подтверждения удаления файла карты
    if (m_ShowDeleteConfirmModal) {
        ImGui::OpenPopup("Delete Map?##Modal");
    }
    if (ImGui::BeginPopupModal("Delete Map?##Modal", &m_ShowDeleteConfirmModal, ImGuiWindowFlags_AlwaysAutoResize)) {
        std::string delStem = std::filesystem::path(m_MapTargetForAction).stem().string();
        ImGui::Text("Are you sure you want to permanently delete '%s'?", delStem.c_str());
        ImGui::TextDisabled("File: %s", m_MapTargetForAction.c_str());
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.8f, 0.2f, 0.2f, 1.0f));
        if (ImGui::Button("Yes, Delete", ImVec2(120, 0))) {
            try {
                if (std::filesystem::exists(m_MapTargetForAction)) {
                    std::filesystem::remove(m_MapTargetForAction);
                    EditorLog::Add("[INFO] Map deleted: " + m_MapTargetForAction);
                    if (m_CurrentMapFilePath == m_MapTargetForAction) {
                        m_CurrentMapFilePath = "";
                        m_CurrentMapName = "Untitled";
                    }
                }
            } catch (const std::exception& e) {
                EditorLog::Add(std::string("[ERROR] Failed to delete map: ") + e.what());
            }
            m_ShowDeleteConfirmModal = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::PopStyleColor();

        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(100, 0))) {
            m_ShowDeleteConfirmModal = false;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }
}
