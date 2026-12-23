#include "EditorApp.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

void EditorApp::RenderViewportPanel(float dt, float x, float y, float w, float h, ImGuiWindowFlags flags) {
    // центральная панель Viewport: интерактивный холст сцены и панель инструментов
    ImGui::SetNextWindowPos(ImVec2(x, y), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(w, h), ImGuiCond_Always);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
    ImGui::Begin("Viewport", nullptr, flags);
    {
        // кнопки режимов в верхней строке вьюпорта (физика, сетка, симметрия, центрирование, слежение камеры)
        ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(6, 4));
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(6, 4));

        if (m_IsPlaying) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.65f, 0.2f, 1.0f));
            if (ImGui::Button("PLAYING (P)")) m_IsPlaying = false;
            ImGui::PopStyleColor();
        } else {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.45f, 0.1f, 1.0f));
            if (ImGui::Button("BUILD MODE (P)")) {
                m_IsPlaying = true;
                m_PanPausedFollow = false;
            }
            ImGui::PopStyleColor();
        }

        ImGui::SameLine();
        if (m_SnapToGrid) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.55f, 0.85f, 1.0f));
            char snapLbl[32];
            snprintf(snapLbl, sizeof(snapLbl), "Snap: %.1fm", m_GridSize);
            if (ImGui::Button(snapLbl)) {
                if (m_GridSize < 0.9f) m_GridSize = 1.0f;
                else { m_SnapToGrid = false; m_GridSize = 0.5f; }
            }
            ImGui::PopStyleColor();
        } else {
            if (ImGui::Button("Snap: OFF")) {
                m_SnapToGrid = true;
                m_GridSize = 0.5f;
            }
        }

        ImGui::SameLine();
        if (m_ShowSymmetryPreview) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.15f, 0.6f, 0.75f, 1.0f));
            if (ImGui::Button("Sym Ghost: ON")) m_ShowSymmetryPreview = false;
            ImGui::PopStyleColor();
        } else {
            if (ImGui::Button("Sym Ghost: OFF")) m_ShowSymmetryPreview = true;
        }

        ImGui::SameLine();
        if (ImGui::Button("Center (F)")) {
            CenterCamera(true);
        }

        ImGui::SameLine();
        if (m_CameraFollowPlayer) {
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.2f, 0.6f, 0.85f, 1.0f));
            if (ImGui::Button("Track Cam: ON")) m_CameraFollowPlayer = false;
            ImGui::PopStyleColor();
        } else {
            if (ImGui::Button("Track Cam: OFF")) {
                m_CameraFollowPlayer = true;
                m_PanPausedFollow = false;
            }
        }

        if (m_SelectedEntity != 0 && m_Scene.GetEntities().count(m_SelectedEntity)) {
            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.45f, 0.75f, 1.0f));
            if (ImGui::Button("Mirror X")) {
                DuplicateEntitySymmetrically(m_SelectedEntity, true, false);
            }
            ImGui::PopStyleColor();

            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.3f, 0.45f, 0.75f, 1.0f));
            if (ImGui::Button("Mirror Y")) {
                DuplicateEntitySymmetrically(m_SelectedEntity, false, true);
            }
            ImGui::PopStyleColor();

            ImGui::SameLine();
            if (ImGui::Button("Duplicate")) {
                DuplicateEntity(m_SelectedEntity, {1.0f, 0.0f});
            }

            ImGui::SameLine();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.7f, 0.2f, 0.2f, 1.0f));
            if (ImGui::Button("Delete")) {
                DeleteSelectedEntity();
            }
            ImGui::PopStyleColor();
        }

        ImGui::PopStyleVar(2);
        ImGui::Separator();

        ImVec2 vp = ImGui::GetContentRegionAvail();
        if (vp.x > 0 && vp.y > 0) {
            // если размер области холста изменился, подгоняем под него размер текстуры фреймбуфера и пропорции камеры
            if ((int)vp.x != m_SceneFB->GetWidth() || (int)vp.y != m_SceneFB->GetHeight()) {
                m_SceneFB->Resize((int)vp.x, (int)vp.y);
                float a = vp.x / vp.y;
                m_Camera.SetProjection(-m_CamH * a, m_CamH * a, -m_CamH, m_CamH);
            }
            // невидимая кнопка на весь холст перехватывает клики и зажатия мыши для работы с объектами и камерой
            ImGui::InvisibleButton("##ViewportCanvas", vp,
                ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);

            ImVec2 p0 = ImGui::GetItemRectMin();
            ImVec2 p1 = ImGui::GetItemRectMax();
            bool isHovered = ImGui::IsItemHovered();
            bool isActive  = ImGui::IsItemActive();
            ImVec2 mousePos = ImGui::GetMousePos();
            ImDrawList* draw = ImGui::GetWindowDrawList();

            // рисуем текстуру фреймбуфера внутри холста; UV (0,1)->(1,0) переворачивают картинку OpenGL вертикально
            draw->AddImage((ImTextureID)(uintptr_t)m_SceneFB->GetColorAttachmentID(),
                           p0, p1, ImVec2(0, 1), ImVec2(1, 0));

            // переводит мировые координаты точки (метры) в экранные пиксели внутри окна Viewport
            auto worldToScreen = [&](const glm::vec2& wp) -> ImVec2 {
                glm::mat4 vpMat = m_Camera.GetViewProjectionMatrix();
                glm::vec4 ndc = vpMat * glm::vec4(wp.x, wp.y, 0.0f, 1.0f);
                float scrX = p0.x + ((ndc.x + 1.0f) * 0.5f) * (p1.x - p0.x);
                float scrY = p0.y + ((1.0f - ndc.y) * 0.5f) * (p1.y - p0.y);
                return ImVec2(scrX, scrY);
            };

            // обратное преобразование через glm::inverse: переводим пиксели курсора мыши в мировые координаты сцены
            float normX = ((mousePos.x - p0.x) / (p1.x - p0.x)) * 2.0f - 1.0f;
            float normY = 1.0f - ((mousePos.y - p0.y) / (p1.y - p0.y)) * 2.0f;
            glm::mat4 invVP = glm::inverse(m_Camera.GetViewProjectionMatrix());
            glm::vec4 worldPos4 = invVP * glm::vec4(normX, normY, 0.0f, 1.0f);
            glm::vec2 worldMouse = { worldPos4.x, worldPos4.y };

            // приближение и отдаление колесиком мыши прямо над холстом
            if (isHovered) {
                float wheel = ImGui::GetIO().MouseWheel;
                if (wheel != 0.0f) {
                    m_Zoom = glm::clamp(m_Zoom + wheel * 0.15f, 0.2f, 4.0f);
                    m_Camera.SetZoom(m_Zoom);
                }
            }

            // ручное перемещение камеры мышью (средняя кнопка, пробел/Alt + ЛКМ или перетаскивание пустого фона)
            bool panWithSpace = (ImGui::IsKeyDown(ImGuiKey_Space) || ImGui::IsKeyDown(ImGuiKey_LeftAlt)) && ImGui::IsMouseDown(ImGuiMouseButton_Left);
            bool panWithMmb   = ImGui::IsMouseDown(ImGuiMouseButton_Middle);
            if (isActive && (panWithSpace || panWithMmb)) {
                m_IsPanningCamera = true;
                m_IsDraggingEntity = false;
            }

            if (m_IsPanningCamera) {
                if (ImGui::IsMouseDown(ImGuiMouseButton_Left) || ImGui::IsMouseDown(ImGuiMouseButton_Middle)) {
                    ImVec2 delta = ImGui::GetIO().MouseDelta;
                    if (delta.x != 0.0f || delta.y != 0.0f) {
                        m_PanPausedFollow = true;
                        float worldUnitsPerPixel = (m_CamH * 2.0f / m_Zoom) / (p1.y - p0.y);
                        m_CameraPos.x -= delta.x * worldUnitsPerPixel;
                        m_CameraPos.y += delta.y * worldUnitsPerPixel;
                        m_Camera.SetPosition(m_CameraPos);
                    }
                    ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
                } else {
                    m_IsPanningCamera = false;
                }
            }

            // быстрый фокус камеры по клавише F или Home
            if (isHovered && (ImGui::IsKeyPressed(ImGuiKey_F) || ImGui::IsKeyPressed(ImGuiKey_Home))) {
                CenterCamera(true);
            }

            // проверяем попадание курсора мыши в прямоугольники объектов сцены и выбираем ближайший по центру
            uint32_t hoveredEntity = 0;
            if (isHovered && !m_IsDraggingEntity && !m_IsPanningCamera) {
                float hitDistSq = 1e9f;
                for (uint32_t id : m_Scene.GetEntities()) {
                    if (!m_Scene.HasComponent<Engine::TransformComponent>(id)) continue;
                    auto& tc = m_Scene.GetComponent<Engine::TransformComponent>(id);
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

            // клик левой кнопкой по объекту начинает его перетаскивание, а клик по пустому месту двигает камеру
            if (isHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !panWithSpace) {
                if (hoveredEntity != 0) {
                    m_SelectedEntity = hoveredEntity;
                    m_IsDraggingEntity = true;
                    m_IsPanningCamera = false;
                    m_DragOffset = m_Scene.GetComponent<Engine::TransformComponent>(m_SelectedEntity).Position - worldMouse;
                } else {
                    m_SelectedEntity = 0;
                    m_IsDraggingEntity = false;
                    m_IsPanningCamera = true;
                }
            }

            // обновление координат объекта при перетаскивании мышью в реальном времени
            if (m_IsDraggingEntity) {
                ImGui::SetMouseCursor(ImGuiMouseCursor_ResizeAll);
                if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                    if (m_SelectedEntity != 0 && m_Scene.GetEntities().count(m_SelectedEntity) &&
                        m_Scene.HasComponent<Engine::TransformComponent>(m_SelectedEntity)) {
                        if (m_SelectedEntity == m_PlayerId && m_CameraFollowPlayer) {
                            m_PanPausedFollow = false;
                        }
                        // плавно прокручиваем камеру, если объект поднесли близко к краю окна Viewport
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
                            m_CameraPos.x += (edgeScroll.x * edgeSpeed / m_Zoom) * dt;
                            m_CameraPos.y += (edgeScroll.y * edgeSpeed / m_Zoom) * dt;
                            m_Camera.SetPosition(m_CameraPos);
                        }

                        // применяем округление к шагу сетки, если включен режим Snap
                        auto& tc = m_Scene.GetComponent<Engine::TransformComponent>(m_SelectedEntity);
                        glm::vec2 newPos = worldMouse + m_DragOffset;
                        if (m_SnapToGrid) {
                            newPos.x = std::round(newPos.x / m_GridSize) * m_GridSize;
                            newPos.y = std::round(newPos.y / m_GridSize) * m_GridSize;
                        }
                        tc.Position = newPos;

                        // синхронизируем новую позицию с физическим телом Box2D и базовой высотой монетки
                        if (m_Physics && m_Scene.HasComponent<Engine::RigidBodyComponent>(m_SelectedEntity)) {
                            auto& rb = m_Scene.GetComponent<Engine::RigidBodyComponent>(m_SelectedEntity);
                            if (rb.Initialized && b2Body_IsValid(rb.BodyId)) {
                                m_Physics->SetTransform(rb.BodyId, newPos, glm::radians(tc.Rotation));
                            }
                        }
                        if (m_Scene.HasComponent<Engine::CollectibleComponent>(m_SelectedEntity)) {
                            m_Scene.GetComponent<Engine::CollectibleComponent>(m_SelectedEntity).BaseY = newPos.y;
                        }
                    }
                } else {
                    m_IsDraggingEntity = false;
                }
            }

            // клик правой кнопкой мыши открывает контекстное меню создания объектов прямо в точке курсора
            if (isHovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
                if (hoveredEntity != 0) {
                    m_SelectedEntity = hoveredEntity;
                }
                m_RmbSpawnWorldPos = worldMouse;
                if (m_SnapToGrid) {
                    m_RmbSpawnWorldPos.x = std::round(m_RmbSpawnWorldPos.x / m_GridSize) * m_GridSize;
                    m_RmbSpawnWorldPos.y = std::round(m_RmbSpawnWorldPos.y / m_GridSize) * m_GridSize;
                }
                ImGui::OpenPopup("ViewportContextMenu");
            }

            if (ImGui::BeginPopup("ViewportContextMenu")) {
                char spawnHeader[64];
                snprintf(spawnHeader, sizeof(spawnHeader), "Create at (%.1f, %.1f):", m_RmbSpawnWorldPos.x, m_RmbSpawnWorldPos.y);
                ImGui::TextColored(ImVec4(0.3f, 0.85f, 1.0f, 1.0f), "%s", spawnHeader);
                ImGui::Separator();
                if (ImGui::MenuItem("Create Platform here"))   CreatePlatformAt(m_RmbSpawnWorldPos);
                if (ImGui::MenuItem("Create Crate here"))      CreateCrateAt(m_RmbSpawnWorldPos);
                if (ImGui::MenuItem("Create Coin here"))       CreateCoinAt(m_RmbSpawnWorldPos);
                if (ImGui::MenuItem("Create Sprite Box here")) CreateSpriteAt(m_RmbSpawnWorldPos);
                if (m_SelectedEntity != 0 && m_Scene.GetEntities().count(m_SelectedEntity)) {
                    ImGui::Separator();
                    ImGui::TextDisabled("Selected Entity Actions:");
                    if (ImGui::MenuItem("Duplicate (Ctrl+D)"))      DuplicateEntity(m_SelectedEntity, {1.0f, 0.0f});
                    if (ImGui::MenuItem("Mirror X (Across X=0)"))   DuplicateEntitySymmetrically(m_SelectedEntity, true, false);
                    if (ImGui::MenuItem("Mirror Y (Across Y=0)"))   DuplicateEntitySymmetrically(m_SelectedEntity, false, true);
                    ImGui::Separator();
                    if (ImGui::MenuItem("Delete (Del)"))            DeleteSelectedEntity();
                }
                ImGui::EndPopup();
            }

            // PushClipRect обрезает все векторные линии и рамки строго по прямоугольнику холста Viewport
            draw->PushClipRect(p0, p1, true);

            // полупрозрачная визуальная сетка привязки поверх сцены (рисуется только когда включен Snap)
            if (m_SnapToGrid && m_GridSize > 0.05f) {
                glm::vec4 tlW = invVP * glm::vec4(-1.0f,  1.0f, 0.0f, 1.0f);
                glm::vec4 brW = invVP * glm::vec4( 1.0f, -1.0f, 0.0f, 1.0f);
                float pxPerCell = std::abs(worldToScreen({m_GridSize, 0.0f}).x - worldToScreen({0.0f, 0.0f}).x);
                if (pxPerCell >= 8.0f) {
                    float startX = std::floor(std::min(tlW.x, brW.x) / m_GridSize) * m_GridSize;
                    float endX   = std::ceil(std::max(tlW.x, brW.x) / m_GridSize) * m_GridSize;
                    float startY = std::floor(std::min(tlW.y, brW.y) / m_GridSize) * m_GridSize;
                    float endY   = std::ceil(std::max(tlW.y, brW.y) / m_GridSize) * m_GridSize;
                    ImU32 gridCol = IM_COL32(140, 175, 220, 32);
                    for (float gx = startX; gx <= endX; gx += m_GridSize) {
                        float sx = worldToScreen({gx, 0.0f}).x;
                        draw->AddLine(ImVec2(sx, p0.y), ImVec2(sx, p1.y), gridCol, 1.0f);
                    }
                    for (float gy = startY; gy <= endY; gy += m_GridSize) {
                        float sy = worldToScreen({0.0f, gy}).y;
                        draw->AddLine(ImVec2(p0.x, sy), ImVec2(p1.x, sy), gridCol, 1.0f);
                    }
                }
            }

            // тонкая голубая обводка вокруг объекта, на который просто наведен курсор мыши
            if (hoveredEntity != 0 && hoveredEntity != m_SelectedEntity &&
                m_Scene.HasComponent<Engine::TransformComponent>(hoveredEntity)) {
                auto& htc = m_Scene.GetComponent<Engine::TransformComponent>(hoveredEntity);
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

            // желтая рамка выделенного объекта с маркерами по углам и голубой фантом симметрии
            if (m_SelectedEntity != 0 && m_Scene.GetEntities().count(m_SelectedEntity) &&
                m_Scene.HasComponent<Engine::TransformComponent>(m_SelectedEntity)) {
                auto& tc = m_Scene.GetComponent<Engine::TransformComponent>(m_SelectedEntity);
                float hw = tc.Scale.x * 0.5f;
                float hh = tc.Scale.y * 0.5f;

                ImVec2 s1 = worldToScreen({tc.Position.x - hw, tc.Position.y + hh});
                ImVec2 s2 = worldToScreen({tc.Position.x + hw, tc.Position.y - hh});
                float leftX = std::min(s1.x, s2.x);
                float rightX = std::max(s1.x, s2.x);
                float topY = std::min(s1.y, s2.y);
                float botY = std::max(s1.y, s2.y);

                draw->AddRect(ImVec2(leftX - 2, topY - 2), ImVec2(rightX + 2, botY + 2),
                              IM_COL32(255, 215, 0, 255), 2.0f, 0, 2.0f);
                constexpr float hSz = 3.5f;
                ImU32 handleCol = IM_COL32(255, 235, 110, 255);
                draw->AddRectFilled(ImVec2(leftX - 2 - hSz, topY - 2 - hSz), ImVec2(leftX - 2 + hSz, topY - 2 + hSz), handleCol);
                draw->AddRectFilled(ImVec2(rightX + 2 - hSz, topY - 2 - hSz), ImVec2(rightX + 2 + hSz, topY - 2 + hSz), handleCol);
                draw->AddRectFilled(ImVec2(leftX - 2 - hSz, botY + 2 - hSz), ImVec2(leftX - 2 + hSz, botY + 2 + hSz), handleCol);
                draw->AddRectFilled(ImVec2(rightX + 2 - hSz, botY + 2 - hSz), ImVec2(rightX + 2 + hSz, botY + 2 + hSz), handleCol);

                std::string selTag = "Entity";
                if (m_Scene.HasComponent<Engine::TagComponent>(m_SelectedEntity)) {
                    selTag = m_Scene.GetComponent<Engine::TagComponent>(m_SelectedEntity).Name;
                }
                char badgeTxt[64];
                snprintf(badgeTxt, sizeof(badgeTxt), "%s (%.1f, %.1f)", selTag.c_str(), tc.Position.x, tc.Position.y);
                ImVec2 bSz = ImGui::CalcTextSize(badgeTxt);
                draw->AddRectFilled(ImVec2(leftX, topY - bSz.y - 6),
                                    ImVec2(leftX + bSz.x + 8, topY - 2),
                                    IM_COL32(20, 20, 30, 220), 3.0f);
                draw->AddText(ImVec2(leftX + 4, topY - bSz.y - 4), IM_COL32(255, 220, 80, 255), badgeTxt);

                if (m_ShowSymmetryPreview) {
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

            // затемнение холста и крупная надпись победы или проигрыша прямо внутри окна Viewport
            if (m_GameState.GameOver) {
                draw->AddRectFilled(p0, p1, IM_COL32(0, 0, 0, 160));

                float cx = (p0.x + p1.x) * 0.5f;
                float cy = (p0.y + p1.y) * 0.45f;
                const char* title = m_GameState.Won ? "YOU WIN!" : "GAME OVER";
                ImU32 titleCol = m_GameState.Won ? IM_COL32(60, 255, 60, 255) : IM_COL32(255, 60, 60, 255);

                ImGui::SetWindowFontScale(2.5f);
                ImVec2 tsz = ImGui::CalcTextSize(title);
                draw->AddText(ImVec2(cx - tsz.x * 0.5f, cy - tsz.y * 0.5f), titleCol, title);

                ImGui::SetWindowFontScale(1.2f);
                const char* sub = m_GameState.Won ? "All coins collected! Press R to play again" : "Fell into abyss! Press R to Restart";
                ImVec2 ssz = ImGui::CalcTextSize(sub);
                draw->AddText(ImVec2(cx - ssz.x * 0.5f, cy + 32.0f), IM_COL32(240, 240, 240, 255), sub);
                ImGui::SetWindowFontScale(1.0f);
            }

            // информационная строка в левом верхнем углу холста: текущая карта, мировые координаты мыши и камеры
            {
                char coordBuf[280];
                if (isHovered) {
                    snprintf(coordBuf, sizeof(coordBuf),
                             "Map: %s   |   Mouse: (%.1f, %.1f)   |   Cam: (%.1f, %.1f)   |   Drag: Pan  |  F: Center",
                             m_CurrentMapName.c_str(), worldMouse.x, worldMouse.y,
                             m_CameraPos.x, m_CameraPos.y);
                } else {
                    snprintf(coordBuf, sizeof(coordBuf),
                             "Map: %s   |   Cam: (%.1f, %.1f)",
                             m_CurrentMapName.c_str(), m_CameraPos.x, m_CameraPos.y);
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
}
