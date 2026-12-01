#ifndef CLIENT_UI_UTILS_AUDIO_PREFERENCES_H
#define CLIENT_UI_UTILS_AUDIO_PREFERENCES_H

#include "common/config/game_config.h"

class AudioManager;

namespace AudioPreferences {

void restore(AudioManager& audioManager, const AudioConfig& config);
void setMusicVolume(AudioManager& audioManager, int value);
void setSoundVolume(AudioManager& audioManager, int value);

}  // namespace AudioPreferences

#endif  // CLIENT_UI_UTILS_AUDIO_PREFERENCES_H
