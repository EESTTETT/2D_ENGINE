#include "engine/core/Logger.hpp"

#include <cstdio>
#include <ctime>
#include <iostream>

namespace Engine {

    // управляющие ANSI коды для окраски текста в консоли
    static constexpr const char* ANSI_RESET  = "\033[0m"; // сбрасывает цвет текста обратно на стандартный
    static constexpr const char* ANSI_YELLOW = "\033[33m";
    static constexpr const char* ANSI_RED    = "\033[31m";
    static constexpr const char* ANSI_GREEN  = "\033[32m";



    // стартовая инициализация логгера
    void Logger::Init() {
        std::printf("%s[LOG]%s Logger initialised.\n", ANSI_GREEN, ANSI_RESET);
    }



    // методы с переменным числом аргументов (...): va_start и va_end собирают аргументы в список va_list
    void Logger::Info(const char* fmt, ...) {
        std::va_list args; // список аргументов переменной длины
        va_start(args, fmt); // собираем аргументы в список
        Log(Level::Info, fmt, args); // вызываем общую внутреннюю функцию печати
        va_end(args); // освобождаем ресурсы, связанные со списком аргументов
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



    // печатает текущую дату, время, уровень важности и само сообщение в стандартный вывод
    void Logger::Log(Level level, const char* fmt, std::va_list args) {
        // берем системное время и форматируем его в строку вида ГГГГ-ММ-ДД ЧЧ:ММ:СС
        std::time_t now = std::time(nullptr);
        std::tm*    ltm = std::localtime(&now);
        char timeBuf[20];
        std::strftime(timeBuf, sizeof(timeBuf), "%Y-%m-%d %H:%M:%S", ltm);

        // подбираем цвет и текстовый тег под уровень сообщения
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

        // выводим цветную шапку сообщения
        std::printf("%s[%s]  %s : ", colour, tag, timeBuf);

        // vprintf работает как printf, но принимает уже собранный список аргументов va_list
        std::vprintf(fmt, args);

        // сбрасываем цвет обратно на стандартный и переводим строку
        std::printf("%s\n", ANSI_RESET);
    }

}
