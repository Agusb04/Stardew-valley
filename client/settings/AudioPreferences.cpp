#include "settings/AudioPreferences.h"

#include <algorithm>
#include <cstdint>

#include "client/audio/AudioManager.h"
#include "settings/ClientSettings.h"

void AudioPreferences::restore(AudioManager& audioManager, const AudioConfig& config) {
    audioManager.setMusicVolume(static_cast<std::uint8_t>(
            std::clamp(ClientSettings::musicVolume(config.music_volume), 0, 100)));
    audioManager.setSoundVolume(static_cast<std::uint8_t>(
            std::clamp(ClientSettings::soundVolume(config.sound_volume), 0, 100)));
}

void AudioPreferences::setMusicVolume(AudioManager& audioManager, int value) {
    audioManager.setMusicVolume(static_cast<std::uint8_t>(value));
    ClientSettings::setMusicVolume(value);
}

void AudioPreferences::setSoundVolume(AudioManager& audioManager, int value) {
    audioManager.setSoundVolume(static_cast<std::uint8_t>(value));
    ClientSettings::setSoundVolume(value);
}
