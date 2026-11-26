#ifndef CLIENT_AUDIO_AUDIO_MANAGER_H
#define CLIENT_AUDIO_AUDIO_MANAGER_H

#include <SDL_mixer.h>

#include <cstdint>
#include <string>
#include <unordered_map>

#include "common/config/game_config.h"

enum class MusicTrack { STARTUP, TOWN, DUNGEON, GENERAL, TOWN_INDIO, GENERAL_INDIO, STARTUP_INDIO };

enum class SoundEffect {
    UI_CLICK,
    SELECT_SLOT,
    TOOL_USE,
    WATERING_CAN,
    PLANT_CROP,
    HARVEST_CROP,
    ATTACK,
    COLLECT_ANIMAL_PRODUCT,
    NPC_INTERACT,
    CHEST_OPEN,
    PLACE_DECORATION,
    GIFT,
    DONATE,
    END_DAY
};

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
    bool isAvailable() const { return available; }

private:
    static std::string musicPath(MusicTrack track);
    static const char* soundEffectPath(SoundEffect effect);

    Mix_Music* loadMusic(const std::string& path);
    Mix_Chunk* loadSound(const std::string& path);
    static int toMixerVolume(std::uint8_t volume);

    bool available{false};
    bool initializedAudioSubsystem{false};
    std::uint8_t musicVolume{100};
    std::uint8_t soundVolume{100};
    std::unordered_map<std::string, Mix_Music*> musicCache;
    std::unordered_map<std::string, Mix_Chunk*> soundCache;
};

#endif  // CLIENT_AUDIO_AUDIO_MANAGER_H
