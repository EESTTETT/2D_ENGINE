#pragma once

#include <string>
#include <cstdarg>

namespace Engine {

    /// @brief Простой статический логгер с цветным выводом в терминал (ANSI).
    ///
    /// Использование:
    ///   Engine::Logger::Init();
    ///   LOG_INFO("Window created: %dx%d", width, height);
    ///   LOG_WARN("Texture not found: %s", path);
    ///   LOG_ERROR("Failed to initialise GLAD!");
    class Logger {
    public:
        Logger() = delete;

        /// Инициализировать логгер (вызывается один раз при запуске).
        static void Init();

        /// Вывести информационное сообщение (белый/стандартный цвет).
        static void Info(const char* fmt, ...);

        /// Вывести предупреждение (жёлтый цвет).
        static void Warn(const char* fmt, ...);

        /// Вывести сообщение об ошибке (красный цвет).
        static void Error(const char* fmt, ...);

    private:
        /// Общая реализация, используемая методами Info / Warn / Error.
        enum class Level { Info, Warn, Error };
        static void Log(Level level, const char* fmt, std::va_list args);

        static bool s_Initialised;
    };

} // namespace Engine

// Удобные макросы для логирования
#define LOG_INFO(...)  ::Engine::Logger::Info(__VA_ARGS__)
#define LOG_WARN(...)  ::Engine::Logger::Warn(__VA_ARGS__)
#define LOG_ERROR(...) ::Engine::Logger::Error(__VA_ARGS__)
