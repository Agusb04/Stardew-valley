#include "client/audio/AmbientMusicSelector.h"

namespace {
bool isTownZone(MapZone zone) {
    switch (zone) {
        case MapZone::TOWN_MARKET:
        case MapZone::COMMUNITY_CENTER:
        case MapZone::PIERRE_LAND:
        case MapZone::CLINT_LAND:
        case MapZone::MARNIE_LAND:
        case MapZone::ROBIN_LAND:
        case MapZone::COMMUNITY_CENTER_LAND:
        case MapZone::DUNGEON_LAND:
        case MapZone::PIERRE_SHOP:
        case MapZone::CLINT_SHOP:
        case MapZone::MARNIE_SHOP:
        case MapZone::ROBIN_SHOP:
            return true;
        case MapZone::FARM:
        case MapZone::DUNGEON:
        case MapZone::CABIN:
            return false;
    }
    return false;
}
}  // namespace

MusicTrack AmbientMusicSelector::select(MapZone zone, const CharacterAppearance& appearance) {
    const bool indio = CharacterPresets::isIndioSolari(appearance);
    if (zone == MapZone::DUNGEON) {
        return indio ? MusicTrack::DUNGEON_INDIO : MusicTrack::DUNGEON;
    }
    if (isTownZone(zone)) {
        return indio ? MusicTrack::TOWN_INDIO : MusicTrack::TOWN;
    }
    return indio ? MusicTrack::GENERAL_INDIO : MusicTrack::GENERAL;
}
