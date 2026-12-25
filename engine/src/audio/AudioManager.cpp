#include "engine/audio/AudioManager.hpp"
#include "engine/core/Logger.hpp"

namespace Engine {



    // читаем звуковой файл с диска в sf::SoundBuffer (хранит распакованные сэмплы в оперативной памяти)
    void AudioManager::LoadSound(const std::string& name, const std::string& path) {
        auto& buffer = m_Buffers[name]; //unordered_map
        if (!buffer.loadFromFile(path)) { //метод sfml загрузка фвайла в буфер из диска
            LOG_ERROR("AudioManager: failed to load sound \"%s\" from \"%s\"",
                      name.c_str(), path.c_str());
            m_Buffers.erase(name);
            return;
        }
        LOG_INFO("AudioManager: loaded sound \"%s\"", name.c_str());
    }




    // запускает проигрывание загруженного буфера через новый объект sf::Sound
    void AudioManager::PlaySound(const std::string& name, float volume) {
        auto it = m_Buffers.find(name);
        if (it == m_Buffers.end()) {
            LOG_WARN("AudioManager: sound \"%s\" not loaded", name.c_str());
            return;
        }

        // очищаем уже доигравшие звуки (std::list не двигает соседние элементы и не обрывает активные звуки)
        m_ActiveSounds.remove_if([](const sf::Sound& s) {
            return s.getStatus() == sf::Sound::Status::Stopped; //sf::Sound метод sfml возвращает статус проигрывания звука
        });

        // создаем новый источник звука, ставим громкость и запускаем
        auto& sound = m_ActiveSounds.emplace_back(it->second); //метод std::list: создаёт новый sf::Sound прямо в конце списка
        sound.setVolume(volume);
        sound.play();
    }



    
}
