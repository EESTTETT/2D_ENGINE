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

        // Безопасно удаляем завершившиеся звуки (std::list не инвалидирует адреса играющих sf::Sound)
        m_ActiveSounds.remove_if([](const sf::Sound& s) {
            return s.getStatus() == sf::Sound::Status::Stopped;
        });

        auto& sound = m_ActiveSounds.emplace_back(it->second);
        sound.setVolume(volume);
        sound.play();
    }

} // namespace Engine
