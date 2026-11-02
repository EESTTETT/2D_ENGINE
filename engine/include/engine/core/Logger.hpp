#pragma once

#include <string>
#include <cstdarg>

namespace Engine {

    /// @brief A simple static logger with ANSI-colored terminal output.
    ///
    /// Usage:
    ///   Engine::Logger::Init();
    ///   LOG_INFO("Window created: %dx%d", width, height);
    ///   LOG_WARN("Texture not found: %s", path);
    ///   LOG_ERROR("Failed to initialise GLAD!");
    class Logger {
    public:
        Logger() = delete;

        /// Initialise the logger (call once at startup).
        static void Init();

        /// Log an informational message (white/default colour).
        static void Info(const char* fmt, ...);

        /// Log a warning message (yellow).
        static void Warn(const char* fmt, ...);

        /// Log an error message (red).
        static void Error(const char* fmt, ...);

    private:
        /// Shared implementation used by Info / Warn / Error.
        enum class Level { Info, Warn, Error };
        static void Log(Level level, const char* fmt, std::va_list args);

        static bool s_Initialised;
    };

} // namespace Engine

// ─── Convenience macros ─────────────────────────────────────────────
#define LOG_INFO(...)  ::Engine::Logger::Info(__VA_ARGS__)
#define LOG_WARN(...)  ::Engine::Logger::Warn(__VA_ARGS__)
#define LOG_ERROR(...) ::Engine::Logger::Error(__VA_ARGS__)
