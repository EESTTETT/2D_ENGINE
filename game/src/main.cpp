#include "engine/Engine.hpp"
#include "engine/editor/ImGuiLayer.hpp"
#include "engine/ecs/GameSystems.hpp"

#include <imgui.h>
#include <glad/gl.h>
#include <SFML/Window.hpp>

#include <chrono>
#include <cmath>
#include <deque>
#include <string>

// ── Console ─────────────────────────────────────────────────────────
static std::deque<std::string> g_Log;
static void Log(const std::string& msg) {
    g_Log.push_back(msg);
    if (g_Log.size() > 200) g_Log.pop_front();
}

// ═════════════════════════════════════════════════════════════════════
//  SCRIPTS
// ═════════════════════════════════════════════════════════════════════

class PlayerController : public Engine::ScriptableEntity {
public:
    float MoveSpeed = 8.0f, JumpImpulse = 12.0f;
    Engine::PhysicsWorld* Physics = nullptr;
    Engine::Camera2D*     Camera  = nullptr;
    glm::vec3*            CamPos  = nullptr;
    Engine::AudioManager* Audio   = nullptr;

    void OnCreate() override { Log("[INFO] PlayerController ready."); }

    void OnUpdate(float dt) override {
        if (!Physics || !HasComponent<Engine::RigidBodyComponent>()) return;
        auto& rb = GetComponent<Engine::RigidBodyComponent>();
        if (!rb.Initialized) return;

        glm::vec2 vel = Physics->GetLinearVelocity(rb.BodyId);
        if (Engine::Input::IsKeyPressed(sf::Keyboard::Key::A))      vel.x = -MoveSpeed;
        else if (Engine::Input::IsKeyPressed(sf::Keyboard::Key::D)) vel.x =  MoveSpeed;
        else vel.x *= 0.85f;
        Physics->SetLinearVelocity(rb.BodyId, vel);

        if (Engine::Input::IsKeyPressed(sf::Keyboard::Key::Space)) {
            glm::vec2 v = Physics->GetLinearVelocity(rb.BodyId);
            if (std::abs(v.y) < 0.5f) {
                Physics->ApplyImpulse(rb.BodyId, {0, JumpImpulse});
                if (Audio) Audio->PlaySound("jump");
            }
        }

        if (Camera && CamPos) {
            auto& tc = GetComponent<Engine::TransformComponent>();
            CamPos->x += (tc.Position.x - CamPos->x) * 5.0f * dt;
            CamPos->y += (tc.Position.y - CamPos->y) * 5.0f * dt;
            Camera->SetPosition(*CamPos);
        }
    }
};

// ── Tileset ─────────────────────────────────────────────────────────
static Engine::Texture2D* CreateTilesetTexture() {
    constexpr int tW=16, tH=16, cols=4, rows=2, W=tW*cols, H=tH*rows;
    static uint32_t px[W*H];
    uint32_t c[8]={0xFF22AA22,0xFF888888,0xFFCC8844,0xFF4488DD,
                   0xFF44CC44,0xFF666666,0xFFBB6622,0xFF2266BB};
    for(int ty=0;ty<rows;ty++) for(int tx=0;tx<cols;tx++){
        int i=ty*cols+tx;
        for(int py=0;py<tH;py++) for(int px2=0;px2<tW;px2++){
            int x=tx*tW+px2, y=ty*tH+py;
            px[y*W+x]=(px2==0||py==0||px2==tW-1||py==tH-1)?0xFF111111:c[i];
        }
    }
    static Engine::Texture2D tex(W, H, px);
    return &tex;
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
    Engine::PhysicsWorld physics({0,-20});
    Engine::Texture2D crateTex("assets/textures/crate.png");
    Engine::Texture2D* tilesetTex = CreateTilesetTexture();
    Engine::AudioManager audio;

    // Try loading sounds (graceful if missing)
    audio.LoadSound("jump",    "assets/audio/jump.wav");
    audio.LoadSound("collect", "assets/audio/collect.wav");

    Engine::Scene scene;
    Engine::GameState gameState;
    glm::vec3 cameraPos(0);
    float zoom=1.0f;
    bool isPlaying=true, editorMode=true;
    uint32_t selectedEntity=0, playerId=0;
    int selectedTile=0;
    glm::vec4 bgColor={0.12f,0.12f,0.18f,1};

    // ── Build scene ─────────────────────────────────────────────────
    auto buildScene = [&]() {
        gameState.Reset();

        // Ground
        auto g = scene.CreateEntity("Ground");
        g.GetComponent<Engine::TransformComponent>().Position={0,-10};
        g.GetComponent<Engine::TransformComponent>().Scale={40,2};
        g.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{0.3f,0.65f,0.3f,1}});
        g.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
            Engine::BodyType::Static,{},{20,1},0,0.3f,false});

        // Platforms
        auto mp=[&](const char* n, glm::vec2 p, glm::vec2 h){
            auto e=scene.CreateEntity(n);
            e.GetComponent<Engine::TransformComponent>().Position=p;
            e.GetComponent<Engine::TransformComponent>().Scale=h*2.0f;
            e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{0.5f,0.5f,0.55f,1}});
            e.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
                Engine::BodyType::Static,{},h,0,0.3f,false});
        };
        mp("Platform A",{-5,-4},{4,0.3f});
        mp("Platform B",{ 6,-1},{3,0.3f});
        mp("Platform C",{ 0, 3},{5,0.3f});

        // Player
        auto pl=scene.CreateEntity("Player");
        pl.GetComponent<Engine::TransformComponent>().Position={0,6};
        pl.GetComponent<Engine::TransformComponent>().Scale={1,1};
        pl.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{1,0.85f,0.1f,1}});
        pl.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
            Engine::BodyType::Dynamic,{},{0.5f,0.5f},1,0.5f,false});
        pl.AddComponent<Engine::NativeScriptComponent>().Bind<PlayerController>();
        playerId = pl.GetID();

        // Crates
        for(int i=0;i<4;i++){
            auto c=scene.CreateEntity("Crate "+std::to_string(i));
            c.GetComponent<Engine::TransformComponent>().Position={-3.0f+i*2.5f, 8.0f+i*1.2f};
            c.GetComponent<Engine::TransformComponent>().Scale={0.9f,0.9f};
            c.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{1,1,1,1},&crateTex});
            c.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
                Engine::BodyType::Dynamic,{},{0.45f,0.45f},0.5f,0.4f,false});
        }

        // Coins
        glm::vec2 coinPositions[] = {
            {-4,-3}, {-2,-3}, {0,-3},         // on platform A area
            {5,0}, {7,0},                       // on platform B
            {-2,4}, {0,4}, {2,4},              // on platform C
            {-8,-8}, {8,-8}, {-6,7}, {6,7}     // floating
        };
        int numCoins = sizeof(coinPositions)/sizeof(coinPositions[0]);
        for(int i=0; i<numCoins; i++){
            auto coin = scene.CreateEntity("Coin "+std::to_string(i));
            coin.GetComponent<Engine::TransformComponent>().Position = coinPositions[i];
            coin.GetComponent<Engine::TransformComponent>().Scale = {0.6f, 0.6f};
            coin.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{1.0f,0.85f,0.0f,1.0f}});
            auto& cc = coin.AddComponent<Engine::CollectibleComponent>();
            cc.ScoreValue = 10;
            cc.BaseY = coinPositions[i].y;
            cc.Timer = i * 0.5f; // offset for variety
        }
        gameState.TotalCoins = numCoins;

        // Tilemap
        auto tmE=scene.CreateEntity("Tilemap");
        tmE.GetComponent<Engine::TransformComponent>().Position={-10,-9};
        auto& tm=tmE.AddComponent<Engine::TilemapComponent>();
        tm.Resize(20,2); tm.TileSize=1; tm.CellPixelSize={16,16};
        tm.TilesetColumns=4; tm.TilesetTexture=tilesetTex;
        for(int x=0;x<20;x++){tm.SetTile(x,0,0); tm.SetTile(x,1,2);}

        Log("[INFO] Scene built: "+std::to_string(scene.GetEntityCount())+" entities, "
            +std::to_string(numCoins)+" coins.");
    };

    buildScene();

    auto lastTime = std::chrono::high_resolution_clock::now();

    // ═════════════════════════════════════════════════════════════════
    //  MAIN LOOP
    // ═════════════════════════════════════════════════════════════════
    while (window.IsOpen()) {
        auto now = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        if (dt > 0.05f) dt = 0.05f;

        // ── Events ──────────────────────────────────────────────────
        while (const auto event = window.PollEvents()) {
            Engine::ImGuiLayer::ProcessEvent(*event);
            if (event->is<sf::Event::Closed>()) window.Close();
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Escape) window.Close();
                // F1 = toggle editor/game mode
                if (key->code == sf::Keyboard::Key::F1) {
                    editorMode = !editorMode;
                    Log(editorMode ? "[INFO] Editor mode ON" : "[INFO] Standalone game mode");
                }
                // Ctrl+S
                if (key->code == sf::Keyboard::Key::S && key->control)
                    Engine::SceneSerializer::Save(scene, "assets/scenes/default.json");
                // R = restart
                if (key->code == sf::Keyboard::Key::R && gameState.GameOver) {
                    auto ids=scene.GetEntities();
                    for(uint32_t id:ids) scene.DestroyEntity(Engine::Entity(id,&scene));
                    buildScene();
                }
            }
            if (!editorMode || !Engine::ImGuiLayer::WantCaptureMouse()) {
                if (const auto* scroll = event->getIf<sf::Event::MouseWheelScrolled>()) {
                    zoom += scroll->delta*0.1f;
                    zoom = std::max(0.2f, std::min(zoom, 4.0f));
                    camera.SetZoom(zoom);
                }
            }
        }

        // ── Update ──────────────────────────────────────────────────
        if (isPlaying && !gameState.GameOver) {
            gameState.GameTime += dt;

            // Configure scripts
            scene.Each<Engine::NativeScriptComponent>([&](uint32_t id, Engine::NativeScriptComponent& nsc){
                if (auto* pc = dynamic_cast<PlayerController*>(nsc.Instance)) {
                    pc->Physics=&physics; pc->Camera=&camera;
                    pc->CamPos=&cameraPos; pc->Audio=&audio;
                }
            });

            scene.OnUpdate(dt, physics);
            Engine::GameSystems::UpdateCollectibles(scene, dt);
            Engine::GameSystems::CheckCollection(scene, playerId, gameState, &audio);
        }

        // ── Render ──────────────────────────────────────────────────
        if (editorMode) {
            // Render to framebuffer for ImGui viewport
            sceneFB.Bind();
        } else {
            // Standalone: render directly to screen
            auto sz = window.GetNativeWindow().getSize();
            glViewport(0,0,(int)sz.x,(int)sz.y);
            float a = (float)sz.x/(float)sz.y;
            camera.SetProjection(-camH*a, camH*a, -camH, camH);
        }

        glClearColor(bgColor.r, bgColor.g, bgColor.b, bgColor.a);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        Engine::Renderer2D::ResetStats();
        scene.OnRender(camera);

        if (editorMode) sceneFB.Unbind();

        auto stats = Engine::Renderer2D::GetStats();

        // ── HUD (always shown) ──────────────────────────────────────
        if (!editorMode) {
            // Minimal ImGui overlay for score in standalone mode
            Engine::ImGuiLayer::Begin();

            ImGui::SetNextWindowPos(ImVec2(10,10));
            ImGui::SetNextWindowSize(ImVec2(220,0));
            ImGui::Begin("##HUD", nullptr,
            ImGuiWindowFlags_NoTitleBar|ImGuiWindowFlags_NoResize|
            ImGuiWindowFlags_NoMove|ImGuiWindowFlags_NoBackground|
            ImGuiWindowFlags_AlwaysAutoResize|ImGuiWindowFlags_NoInputs|
            ImGuiWindowFlags_NoFocusOnAppearing|ImGuiWindowFlags_NoBringToFrontOnFocus);
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1,1,0.2f,1));
            ImGui::Text("SCORE: %d", gameState.Score);
            ImGui::Text("COINS: %d / %d", gameState.Collected, gameState.TotalCoins);
            ImGui::Text("TIME: %.1fs", gameState.GameTime);
            ImGui::PopStyleColor();
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.6f,0.6f,0.6f,1));
            ImGui::Text("F1=Editor  R=Restart");
            ImGui::PopStyleColor();
            ImGui::End();

            // Game Over overlay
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

        // ── Editor UI ───────────────────────────────────────────────
        if (editorMode) {
            auto winSz = window.GetNativeWindow().getSize();
            glViewport(0,0,(int)winSz.x,(int)winSz.y);
            glClearColor(0.08f,0.08f,0.10f,1);
            glClear(GL_COLOR_BUFFER_BIT);

            Engine::ImGuiLayer::Begin();
            ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport());

            // Menu
            if (ImGui::BeginMainMenuBar()) {
                if (ImGui::BeginMenu("File")) {
                    if (ImGui::MenuItem("Save Scene","Ctrl+S"))
                        Engine::SceneSerializer::Save(scene,"assets/scenes/default.json");
                    if (ImGui::MenuItem("Load Scene"))
                        Engine::SceneSerializer::Load(scene,"assets/scenes/default.json");
                    if (ImGui::MenuItem("Restart Game")) {
                        auto ids=scene.GetEntities();
                        for(uint32_t id:ids) scene.DestroyEntity(Engine::Entity(id,&scene));
                        buildScene();
                    }
                    ImGui::Separator();
                    if (ImGui::MenuItem("Exit")) window.Close();
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Entity")) {
                    if (ImGui::MenuItem("Create Empty")) {
                        selectedEntity = scene.CreateEntity("New Entity").GetID();
                    }
                    if (ImGui::MenuItem("Create Physics Box")) {
                        auto e=scene.CreateEntity("PhysicsBox");
                        e.GetComponent<Engine::TransformComponent>().Position={0,5};
                        e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{0.8f,0.4f,0.2f,1}});
                        e.AddComponent<Engine::RigidBodyComponent>(Engine::RigidBodyComponent{
                            Engine::BodyType::Dynamic,{},{0.5f,0.5f},1,0.4f,false});
                        selectedEntity=e.GetID();
                    }
                    if (ImGui::MenuItem("Create Coin")) {
                        auto e=scene.CreateEntity("Coin");
                        e.GetComponent<Engine::TransformComponent>().Position={0,2};
                        e.GetComponent<Engine::TransformComponent>().Scale={0.6f,0.6f};
                        e.AddComponent<Engine::SpriteComponent>(Engine::SpriteComponent{{1,0.85f,0,1}});
                        auto& cc=e.AddComponent<Engine::CollectibleComponent>();
                        cc.BaseY=2; gameState.TotalCoins++;
                        selectedEntity=e.GetID();
                    }
                    ImGui::EndMenu();
                }
                if (ImGui::BeginMenu("Mode")) {
                    if (ImGui::MenuItem("Standalone Game (F1)")) editorMode=false;
                    ImGui::EndMenu();
                }
                ImGui::EndMainMenuBar();
            }

            // Viewport
            ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0,0));
            ImGui::Begin("Viewport");
            {
                ImVec2 vp=ImGui::GetContentRegionAvail();
                if(vp.x>0&&vp.y>0){
                    if((int)vp.x!=sceneFB.GetWidth()||(int)vp.y!=sceneFB.GetHeight()){
                        sceneFB.Resize((int)vp.x,(int)vp.y);
                        float a=vp.x/vp.y;
                        camera.SetProjection(-camH*a,camH*a,-camH,camH);
                    }
                    ImGui::Image((ImTextureID)(uintptr_t)sceneFB.GetColorAttachmentID(),
                                 vp, ImVec2(0,1), ImVec2(1,0));
                }
            }
            ImGui::End();
            ImGui::PopStyleVar();

            // Controls
            ImGui::Begin("Controls");
            {
                if(isPlaying){if(ImGui::Button("Pause")){isPlaying=false;}}
                else{if(ImGui::Button("Play")){isPlaying=true;}}
                ImGui::SameLine(); ImGui::Text("%s",isPlaying?"PLAYING":"PAUSED");
                ImGui::Separator();
                ImGui::ColorEdit4("Background",&bgColor.r);
                ImGui::SliderFloat("Zoom",&zoom,0.2f,4.0f); camera.SetZoom(zoom);
                ImGui::Separator();
                ImGui::Text("F1 = Standalone Mode");
            }
            ImGui::End();

            // Game Info
            ImGui::Begin("Game");
            {
                ImGui::Text("Score: %d", gameState.Score);
                ImGui::Text("Coins: %d / %d", gameState.Collected, gameState.TotalCoins);
                ImGui::Text("Time: %.1fs", gameState.GameTime);
                if(gameState.Won) ImGui::TextColored(ImVec4(0.2f,1,0.2f,1),"YOU WIN!");
                ImGui::Separator();
                if(ImGui::Button("Restart Game")) {
                    auto ids=scene.GetEntities();
                    for(uint32_t id:ids) scene.DestroyEntity(Engine::Entity(id,&scene));
                    buildScene();
                }
            }
            ImGui::End();

            // Hierarchy
            ImGui::Begin("Scene Hierarchy");
            {
                ImGui::Text("Entities (%zu)", scene.GetEntityCount()); ImGui::Separator();
                for(uint32_t id : scene.GetEntities()){
                    auto& tag=scene.GetComponent<Engine::TagComponent>(id);
                    ImGuiTreeNodeFlags f=ImGuiTreeNodeFlags_Leaf|ImGuiTreeNodeFlags_SpanAvailWidth;
                    if(selectedEntity==id) f|=ImGuiTreeNodeFlags_Selected;
                    const char* ico=" ";
                    if(scene.HasComponent<Engine::NativeScriptComponent>(id)) ico="[S] ";
                    else if(scene.HasComponent<Engine::CollectibleComponent>(id)) ico="[C] ";
                    else if(scene.HasComponent<Engine::RigidBodyComponent>(id)) ico="[P] ";
                    else if(scene.HasComponent<Engine::TilemapComponent>(id)) ico="[T] ";
                    bool op=ImGui::TreeNodeEx((void*)(uintptr_t)id,f,"%s%s",ico,tag.Name.c_str());
                    if(ImGui::IsItemClicked()) selectedEntity=id;
                    if(op) ImGui::TreePop();
                }
                ImGui::Separator();
                if(ImGui::Button("+ Create Entity"))
                    selectedEntity=scene.CreateEntity("New Entity").GetID();
            }
            ImGui::End();

            // Properties
            ImGui::Begin("Properties");
            {
                if(selectedEntity && scene.GetEntities().count(selectedEntity)){
                    auto& tag=scene.GetComponent<Engine::TagComponent>(selectedEntity);
                    char buf[128]; strncpy(buf,tag.Name.c_str(),sizeof(buf)); buf[127]=0;
                    if(ImGui::InputText("Name",buf,sizeof(buf))) tag.Name=buf;
                    ImGui::Separator();
                    if(scene.HasComponent<Engine::TransformComponent>(selectedEntity)){
                        if(ImGui::CollapsingHeader("Transform",ImGuiTreeNodeFlags_DefaultOpen)){
                            auto& tc=scene.GetComponent<Engine::TransformComponent>(selectedEntity);
                            ImGui::DragFloat2("Position",&tc.Position.x,0.1f);
                            ImGui::DragFloat("Rotation",&tc.Rotation,1.0f);
                            ImGui::DragFloat2("Scale",&tc.Scale.x,0.05f,0.01f,100);
                        }
                    }
                    if(scene.HasComponent<Engine::SpriteComponent>(selectedEntity)){
                        if(ImGui::CollapsingHeader("Sprite",ImGuiTreeNodeFlags_DefaultOpen)){
                            auto& sc=scene.GetComponent<Engine::SpriteComponent>(selectedEntity);
                            ImGui::ColorEdit4("Color",&sc.Color.r);
                        }
                    }
                    if(scene.HasComponent<Engine::CollectibleComponent>(selectedEntity)){
                        if(ImGui::CollapsingHeader("Collectible",ImGuiTreeNodeFlags_DefaultOpen)){
                            auto& cc=scene.GetComponent<Engine::CollectibleComponent>(selectedEntity);
                            ImGui::DragInt("Score Value",&cc.ScoreValue,1,1,100);
                            ImGui::DragFloat("Bob Speed",&cc.BobSpeed,0.1f,0,10);
                            ImGui::Text("Collected: %s", cc.Collected?"Yes":"No");
                        }
                    }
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
                    ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(0.7f,0.15f,0.15f,1));
                    if(ImGui::Button("Delete Entity")){
                        scene.DestroyEntity(Engine::Entity(selectedEntity,&scene));
                        selectedEntity=0;
                    }
                    ImGui::PopStyleColor();
                } else ImGui::Text("Select an entity");
            }
            ImGui::End();

            // Stats
            ImGui::Begin("Statistics");
            {
                ImGui::Text("FPS: %.0f",1.0f/dt);
                ImGui::Text("Draw Calls: %u", stats.DrawCalls);
                ImGui::Text("Quads: %u", stats.QuadCount);
                ImGui::Text("Entities: %zu", scene.GetEntityCount());
            }
            ImGui::End();

            // Console
            ImGui::Begin("Console");
            {
                if(ImGui::Button("Clear")) g_Log.clear();
                ImGui::Separator();
                ImGui::BeginChild("S");
                for(auto& m:g_Log){
                    ImVec4 c={0.7f,0.7f,0.7f,1};
                    if(m.find("[ERROR]")!=std::string::npos) c={1,0.3f,0.3f,1};
                    else if(m.find("[WARN]")!=std::string::npos) c={1,0.8f,0.2f,1};
                    ImGui::PushStyleColor(ImGuiCol_Text,c);
                    ImGui::TextUnformatted(m.c_str());
                    ImGui::PopStyleColor();
                }
                if(ImGui::GetScrollY()>=ImGui::GetScrollMaxY()) ImGui::SetScrollHereY(1);
                ImGui::EndChild();
            }
            ImGui::End();

            Engine::ImGuiLayer::End();
        }

        window.OnUpdate();
    }

    Engine::ImGuiLayer::Shutdown();
    Engine::Renderer2D::Shutdown();
    return 0;
}
