#pragma once

#include <SFML/Audio.hpp>

#include <string>
#include <unordered_map>
#include <list>

namespace Engine {

    /// @brief Управляет звуковыми эффектами через SFML Audio.
    ///
    /// Использование:
    ///   AudioManager audio;
    ///   audio.LoadSound("jump", "assets/audio/jump.wav");
    ///   audio.PlaySound("jump");
    class AudioManager {
    public:
        AudioManager()  = default;
        ~AudioManager() = default;

        // Звуковые эффекты
        /// Предзагрузить звуковой эффект из файла.
        void LoadSound(const std::string& name, const std::string& path);

        /// Воспроизвести предзагруженный звуковой эффект.
        void PlaySound(const std::string& name, float volume = 100.0f);

    private:
        std::unordered_map<std::string, sf::SoundBuffer> m_Buffers;
        std::list<sf::Sound>                             m_ActiveSounds;
    };

} // namespace Engine
