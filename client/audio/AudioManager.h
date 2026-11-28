#ifndef CLIENT_AUDIO_AUDIO_MANAGER_H
#define CLIENT_AUDIO_AUDIO_MANAGER_H

#include <cstdint>
#include <memory>
#include <string>

#include "client/audio/AudioTypes.h"
#include "common/config/game_config.h"

class AudioManager {
public:
    explicit AudioManager(const AudioConfig& config);
    ~AudioManager();

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;
    AudioManager(AudioManager&&) = delete;
    AudioManager& operator=(AudioManager&&) = delete;

    void playMusic(MusicTrack track);
    void stopMusic();
    void playSound(SoundEffect effect);
    void playSound(const std::string& path);
    void playUiClick();

    void setMusicVolume(std::uint8_t volume);
    void setSoundVolume(std::uint8_t volume);

    std::uint8_t getMusicVolume() const { return musicVolume; }
    std::uint8_t getSoundVolume() const { return soundVolume; }
    bool isAvailable() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
    static int toMixerVolume(std::uint8_t volume);

    std::uint8_t musicVolume{100};
    std::uint8_t soundVolume{100};
};

#endif  // CLIENT_AUDIO_AUDIO_MANAGER_H
