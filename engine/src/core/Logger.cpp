#include "engine/core/Logger.hpp"

#include <cstdio>
#include <ctime>
#include <iostream>

namespace Engine {

    // ─── ANSI colour codes ──────────────────────────────────────────
    static constexpr const char* ANSI_RESET  = "\033[0m";
    static constexpr const char* ANSI_YELLOW = "\033[33m";
    static constexpr const char* ANSI_RED    = "\033[31m";
    static constexpr const char* ANSI_GREEN  = "\033[32m";

    bool Logger::s_Initialised = false;

    // ─── Init ───────────────────────────────────────────────────────
    void Logger::Init() {
        s_Initialised = true;
        std::printf("%s[LOG]%s Logger initialised.\n", ANSI_GREEN, ANSI_RESET);
    }

    // ─── Public wrappers ────────────────────────────────────────────
    void Logger::Info(const char* fmt, ...) {
        std::va_list args;
        va_start(args, fmt);
        Log(Level::Info, fmt, args);
        va_end(args);
    }

    void Logger::Warn(const char* fmt, ...) {
        std::va_list args;
        va_start(args, fmt);
        Log(Level::Warn, fmt, args);
        va_end(args);
    }

    void Logger::Error(const char* fmt, ...) {
        std::va_list args;
        va_start(args, fmt);
        Log(Level::Error, fmt, args);
        va_end(args);
    }

    // ─── Core implementation ────────────────────────────────────────
    void Logger::Log(Level level, const char* fmt, std::va_list args) {
        // Timestamp
        std::time_t now = std::time(nullptr);
        std::tm*    ltm = std::localtime(&now);
        char timeBuf[20];
        std::strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", ltm);

        // Level tag + colour
        const char* colour = ANSI_RESET;
        const char* tag    = "INFO";
        switch (level) {
            case Level::Info:
                colour = ANSI_RESET;
                tag    = "INFO";
                break;
            case Level::Warn:
                colour = ANSI_YELLOW;
                tag    = "WARN";
                break;
            case Level::Error:
                colour = ANSI_RED;
                tag    = "ERROR";
                break;
        }

        // Print prefix:  [TAG]  2025-05-11 15:36:00 :
        std::printf("%s[%s]  %s : ", colour, tag, timeBuf);

        // Print user message
        std::vprintf(fmt, args);

        // Reset colour and newline
        std::printf("%s\n", ANSI_RESET);
    }

} // namespace Engine
