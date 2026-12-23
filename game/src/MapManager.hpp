#pragma once

#include <cstdint>
#include <string>
#include <vector>

// информация об одном файле сохраненной карты для окна Maps Manager
struct MapFileInfo {
    std::string Name;          // чистое имя карты без расширения
    std::string Filename;      // имя файла с расширением .json
    std::string FullPath;      // относительный путь к файлу на диске
    uintmax_t   FileSizeBytes = 0;
};

// очищает введенное пользователем название карты от лишних пробелов, .json и запрещенных в путях символов
std::string SanitizeMapName(std::string name);

// сканирует папку assets/scenes через std::filesystem и возвращает отсортированный по алфавиту список всех карт
std::vector<MapFileInfo> ScanAvailableMaps();
