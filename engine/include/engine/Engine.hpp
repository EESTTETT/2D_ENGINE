#pragma once

// ─── Core ───────────────────────────────────────────────────────────
#include "engine/core/Logger.hpp"
#include "engine/core/Window.hpp"
#include "engine/core/Input.hpp"

// ─── Renderer ───────────────────────────────────────────────────────
#include "engine/renderer/Shader.hpp"
#include "engine/renderer/Buffer.hpp"
#include "engine/renderer/Texture2D.hpp"
#include "engine/renderer/SubTexture2D.hpp"
#include "engine/renderer/Camera2D.hpp"
#include "engine/renderer/Renderer2D.hpp"
#include "engine/renderer/Framebuffer.hpp"

// ─── Audio ──────────────────────────────────────────────────────────
#include "engine/audio/AudioManager.hpp"

// ─── Physics ────────────────────────────────────────────────────────
#include "engine/physics/PhysicsWorld.hpp"

// ─── ECS ────────────────────────────────────────────────────────────
#include "engine/ecs/Components.hpp"
#include "engine/ecs/Entity.hpp"
#include "engine/ecs/ScriptableEntity.hpp"
#include "engine/ecs/Scene.hpp"
#include "engine/ecs/SceneSerializer.hpp"
