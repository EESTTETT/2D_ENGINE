# ─── Engine static library ───────────────────────────────────────────
add_library(engine STATIC
    # GLAD
    ${CMAKE_SOURCE_DIR}/third_party/glad/src/gl.c

    # Dear ImGui (docking branch)
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_draw.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_tables.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_widgets.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/imgui_demo.cpp
    ${CMAKE_SOURCE_DIR}/third_party/imgui/backends/imgui_impl_opengl3.cpp

    # Core
    src/core/Logger.cpp
    src/core/Window.cpp
    src/core/Input.cpp

    # Renderer
    src/renderer/Shader.cpp
    src/renderer/Buffer.cpp
    src/renderer/Texture2D.cpp
    src/renderer/SubTexture2D.cpp
    src/renderer/Camera2D.cpp
    src/renderer/Renderer2D.cpp
    src/renderer/Framebuffer.cpp

    # Audio
    src/audio/AudioManager.cpp

    # Physics
    src/physics/PhysicsWorld.cpp

    # ECS
    src/ecs/Scene.cpp
    src/ecs/SceneSerializer.cpp

    # Editor
    src/editor/ImGuiLayer.cpp
)

target_include_directories(engine PUBLIC
    ${CMAKE_SOURCE_DIR}/engine/include
    ${CMAKE_SOURCE_DIR}/third_party/glad/include
    ${CMAKE_SOURCE_DIR}/third_party
    ${CMAKE_SOURCE_DIR}/third_party/imgui
    ${CMAKE_SOURCE_DIR}/third_party/imgui/backends
)

target_link_libraries(engine PUBLIC
    SFML::Window
    SFML::Audio
    SFML::System
    glm::glm
    box2d::box2d
)
