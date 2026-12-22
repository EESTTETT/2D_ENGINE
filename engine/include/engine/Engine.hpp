#pragma once

// Ядро
#include "engine/core/Logger.hpp"
#include "engine/core/Window.hpp"
#include "engine/core/Input.hpp"

// Рендерер
#include "engine/renderer/Shader.hpp"
#include "engine/renderer/Buffer.hpp"
#include "engine/renderer/Texture2D.hpp"
#include "engine/renderer/Camera2D.hpp"
#include "engine/renderer/Renderer2D.hpp"
#include "engine/renderer/Framebuffer.hpp"

// Аудио
#include "engine/audio/AudioManager.hpp"

// Физика
#include "engine/physics/PhysicsWorld.hpp"

// ECS (Entity-Component-System)
#include "engine/ecs/Components.hpp"
#include "engine/ecs/Entity.hpp"
#include "engine/ecs/ScriptableEntity.hpp"
#include "engine/ecs/Scene.hpp"
#include "engine/ecs/SceneSerializer.hpp"
