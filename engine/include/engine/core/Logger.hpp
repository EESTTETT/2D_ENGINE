#pragma once

#include <string>
#include <cstdarg>

namespace Engine {

    // статический логгер для цветного вывода сообщений со временем в терминал
    class Logger {
    public:
        Logger() = delete;

        // включает логгер один раз при запуске программы
        static void Init();

        // обычное информационное сообщение 
        static void Info(const char* fmt, ...);

        // предупреждение желтым цветом
        static void Warn(const char* fmt, ...);

        // сообщение об ошибке красным цветом
        static void Error(const char* fmt, ...);

    private:
        // уровни важности
        enum class Level { Info, Warn, Error };
        
        // общая внутренняя функция форматирования и печати строки
        static void Log(Level level, const char* fmt, std::va_list args);
    };

}

// короткие макросы, чтобы удобно писать LOG_INFO(...) в любом месте кода
#define LOG_INFO(...)  ::Engine::Logger::Info(__VA_ARGS__)
#define LOG_WARN(...)  ::Engine::Logger::Warn(__VA_ARGS__)
#define LOG_ERROR(...) ::Engine::Logger::Error(__VA_ARGS__)
