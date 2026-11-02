#pragma once

#include <SFML/Audio.hpp>

#include <string>
#include <unordered_map>
#include <vector>
#include <memory>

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

        // ── Sound effects ───────────────────────────────────────────
        /// Pre-load a sound effect from a file.
        void LoadSound(const std::string& name, const std::string& path);

        /// Play a pre-loaded sound effect.
        void PlaySound(const std::string& name, float volume = 100.0f);

        // ── Music (streaming) ───────────────────────────────────────
        /// Open and play a music track (streamed from disk).
        void PlayMusic(const std::string& path, bool loop = true);

        /// Stop the music.
        void StopMusic();

        /// Set music volume (0..100).
        void SetMusicVolume(float volume);

        /// Is music currently playing?
        bool IsMusicPlaying() const;

    private:
        std::unordered_map<std::string, sf::SoundBuffer> m_Buffers;
        std::vector<sf::Sound>                           m_ActiveSounds;
        std::optional<sf::Music>                         m_Music;
    };

} // namespace Engine
