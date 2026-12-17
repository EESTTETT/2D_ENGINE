#pragma once

#include <SFML/Audio.hpp>

#include <string>
#include <unordered_map>
#include <list>

namespace Engine {

    /// @brief Manages sound effects and background music via SFML Audio.
    ///
    /// Usage:
    ///   AudioManager audio;
    ///   audio.LoadSound("jump", "assets/audio/jump.wav");
    ///   audio.PlaySound("jump");
    ///   audio.PlayMusic("assets/audio/bgm.ogg", true);
    class AudioManager {
    public:
        AudioManager()  = default;
        ~AudioManager() = default;

        // Sound effects
        /// Pre-load a sound effect from a file.
        void LoadSound(const std::string& name, const std::string& path);

        /// Play a pre-loaded sound effect.
        void PlaySound(const std::string& name, float volume = 100.0f);

    private:
        std::unordered_map<std::string, sf::SoundBuffer> m_Buffers;
        std::list<sf::Sound>                             m_ActiveSounds;
    };

} // namespace Engine
