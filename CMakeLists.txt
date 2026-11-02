cmake_minimum_required(VERSION 3.16)
project(My2DEngineProject LANGUAGES C CXX)

# ─── C++ Standard ─────────────────────────────────────────────────────
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# ─── Output directories ──────────────────────────────────────────────
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# ─── Find packages ───────────────────────────────────────────────────
# SFML 3 — capitalized component names, targets: SFML::Window, SFML::Audio
find_package(SFML 3 COMPONENTS Window Audio System REQUIRED)

# Box2D 3
find_package(box2d REQUIRED)

# GLM (header-only math library)
find_package(glm REQUIRED)

# ─── GLAD (bundled in third_party/) ──────────────────────────────────
set(GLAD_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/third_party/glad/include)

# ─── Engine include directory (public API) ───────────────────────────
set(ENGINE_INCLUDE_DIR ${CMAKE_SOURCE_DIR}/engine/include)

# ─── Subdirectories ──────────────────────────────────────────────────
add_subdirectory(engine)
add_subdirectory(game)

# ─── Copy assets/ into the binary output folder ─────────────────────
add_custom_target(copy_assets ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets
        ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/assets
    COMMENT "Copying assets/ -> ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/assets"
)
