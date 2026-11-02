# ─── Game executable ─────────────────────────────────────────────────
add_executable(game
    src/main.cpp
)

target_link_libraries(game PRIVATE
    engine
)

# Make sure assets are copied before we try to run
add_dependencies(game copy_assets)
