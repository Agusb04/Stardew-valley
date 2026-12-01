#ifndef CLIENT_AUDIO_AUDIOCATALOG_H
#define CLIENT_AUDIO_AUDIOCATALOG_H

#include <string>

#include "client/audio/AudioTypes.h"

namespace AudioCatalog {

std::string musicPath(MusicTrack track);
const char* soundEffectPath(SoundEffect effect);

}  // namespace AudioCatalog

#endif  // CLIENT_AUDIO_AUDIOCATALOG_H
