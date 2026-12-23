#include "MapManager.hpp"

#include <algorithm>
#include <filesystem>

std::string SanitizeMapName(std::string name) {
    while (!name.empty() && (name.front() == ' ' || name.front() == '\t')) name.erase(name.begin());
    while (!name.empty() && (name.back() == ' ' || name.back() == '\t')) name.pop_back();

    if (name.size() >= 5 && name.substr(name.size() - 5) == ".json") {
        name = name.substr(0, name.size() - 5);
    }

    for (char& c : name) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<'  || c == '>' || c == '|') {
            c = '_';
        }
    }
    if (name.empty()) name = "Untitled";
    return name;
}

std::vector<MapFileInfo> ScanAvailableMaps() {
    std::vector<MapFileInfo> maps;
    namespace fs = std::filesystem;
    const std::string dir = "assets/scenes";
    if (!fs::exists(dir)) {
        fs::create_directories(dir);
    }
    for (const auto& entry : fs::directory_iterator(dir)) {
        if (!entry.is_regular_file()) continue;
        std::string filename = entry.path().filename().string();
        if (entry.path().extension() == ".json") {
            // пропускаем служебный временный снимок сцены, который создается при входе в игровой режим F1
            if (filename == "active_run.json") continue;

            MapFileInfo info;
            info.Filename = filename;
            info.Name = entry.path().stem().string();
            info.FullPath = entry.path().string();
            try {
                info.FileSizeBytes = entry.file_size();
            } catch (...) {
                info.FileSizeBytes = 0;
            }
            maps.push_back(info);
        }
    }
    std::sort(maps.begin(), maps.end(), [](const MapFileInfo& a, const MapFileInfo& b) {
        return a.Name < b.Name;
    });
    return maps;
}
