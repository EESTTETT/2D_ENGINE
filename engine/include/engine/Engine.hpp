#pragma once

// общий заголовочный файл движка, подключает сразу все подсистемы

// ядро: логирование, окно и ввод
#include "engine/core/Logger.hpp"
#include "engine/core/Window.hpp"
#include "engine/core/Input.hpp"

// рендерер: шейдеры, буферы, текстуры, камера, батчинг и фреймбуфер
#include "engine/renderer/Shader.hpp"
#include "engine/renderer/Buffer.hpp"
#include "engine/renderer/Texture2D.hpp"
#include "engine/renderer/Camera2D.hpp"
#include "engine/renderer/Renderer2D.hpp"
#include "engine/renderer/Framebuffer.hpp"

// звук
#include "engine/audio/AudioManager.hpp"

// физический мир Box2D
#include "engine/physics/PhysicsWorld.hpp"

// архитектура сущностей и компонентов (ECS)
#include "engine/ecs/Components.hpp"
#include "engine/ecs/Entity.hpp"
#include "engine/ecs/ScriptableEntity.hpp"
#include "engine/ecs/Scene.hpp"
#include "engine/ecs/SceneSerializer.hpp"
