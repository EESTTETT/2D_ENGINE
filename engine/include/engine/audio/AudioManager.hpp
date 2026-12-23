#pragma once

#include <SFML/Audio.hpp>

#include <string>
#include <unordered_map>
#include <list>

namespace Engine {

    // SFML Audio
    class AudioManager {
    public:
        AudioManager()  = default;
        ~AudioManager() = default;

        // загружает звуковой файл с диска в память
        void LoadSound(const std::string& name, const std::string& path);

        // проигрывает ранее загруженный звук с громкостью 100
        void PlaySound(const std::string& name, float volume = 100.0f);

    private:
        // словарь загруженных аудиоданных (имя звука -> буфер с сэмплами в памяти)
        std::unordered_map<std::string, sf::SoundBuffer> m_Buffers;
        // список сейчас играющих звуков (std::list не двигает элементы в памяти при вставке)
        std::list<sf::Sound>                             m_ActiveSounds;
    };

} 
