#include "engine/audio/AudioManager.hpp"
#include "engine/core/Logger.hpp"

namespace Engine {

    void AudioManager::LoadSound(const std::string& name, const std::string& path) {
        auto& buffer = m_Buffers[name];
        if (!buffer.loadFromFile(path)) {
            LOG_ERROR("AudioManager: failed to load sound \"%s\" from \"%s\"",
                      name.c_str(), path.c_str());
            m_Buffers.erase(name);
            return;
        }
        LOG_INFO("AudioManager: loaded sound \"%s\"", name.c_str());
    }

    void AudioManager::PlaySound(const std::string& name, float volume) {
        auto it = m_Buffers.find(name);
        if (it == m_Buffers.end()) {
            LOG_WARN("AudioManager: sound \"%s\" not loaded", name.c_str());
            return;
        }

        // Remove finished sounds to free slots
        m_ActiveSounds.erase(
            std::remove_if(m_ActiveSounds.begin(), m_ActiveSounds.end(),
                [](const sf::Sound& s) { return s.getStatus() == sf::Sound::Status::Stopped; }),
            m_ActiveSounds.end()
        );

        m_ActiveSounds.emplace_back(it->second);
        auto& sound = m_ActiveSounds.back();
        sound.setVolume(volume);
        sound.play();
    }

    void AudioManager::PlayMusic(const std::string& path, bool loop) {
        m_Music.emplace();
        if (!m_Music->openFromFile(path)) {
            LOG_ERROR("AudioManager: failed to open music \"%s\"", path.c_str());
            m_Music.reset();
            return;
        }
        m_Music->setLooping(loop);
        m_Music->play();
        LOG_INFO("AudioManager: playing music \"%s\"", path.c_str());
    }

    void AudioManager::StopMusic() {
        if (m_Music) {
            m_Music->stop();
        }
    }

    void AudioManager::SetMusicVolume(float volume) {
        if (m_Music) {
            m_Music->setVolume(volume);
        }
    }

    bool AudioManager::IsMusicPlaying() const {
        return m_Music && m_Music->getStatus() == sf::Music::Status::Playing;
    }

} // namespace Engine
