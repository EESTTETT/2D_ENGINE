#pragma once

#include <deque>
#include <string>

// буфер сообщений для нижней панели Console в редакторе (хранит не больше 200 последних строк)
class EditorLog {
public:
    EditorLog() = delete;

    static void Add(const std::string& msg) {
        auto& buf = GetBuffer();
        buf.push_back(msg);
        if (buf.size() > 200) {
            buf.pop_front();
        }
    }

    static const std::deque<std::string>& GetEntries() {
        return GetBuffer();
    }

    static void Clear() {
        GetBuffer().clear();
    }

private:
    static std::deque<std::string>& GetBuffer() {
        static std::deque<std::string> s_Entries;
        return s_Entries;
    }
};
