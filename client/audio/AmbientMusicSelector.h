#ifndef CLIENT_AUDIO_AMBIENTMUSICSELECTOR_H
#define CLIENT_AUDIO_AMBIENTMUSICSELECTOR_H

#include "client/audio/AudioTypes.h"
#include "common/constants/model/CharacterAppearance.h"
#include "common/constants/model/MapZone.h"

namespace AmbientMusicSelector {

MusicTrack select(MapZone zone, const CharacterAppearance& appearance);

}  // namespace AmbientMusicSelector

#endif  // CLIENT_AUDIO_AMBIENTMUSICSELECTOR_H
