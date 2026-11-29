#include <array>
#include <initializer_list>

#include "client/audio/AmbientMusicSelector.h"
#include "client/audio/AudioCatalog.h"
#include "gtest/gtest.h"

namespace {

TEST(AmbientMusicSelectorTest, SelectsFarmCabinAndDungeonTracks) {
    const CharacterAppearance regular;
    const auto indio = CharacterPresets::INDIO_SOLARI;
    for (const auto zone: {MapZone::FARM, MapZone::CABIN}) {
        EXPECT_EQ(AmbientMusicSelector::select(zone, regular), MusicTrack::GENERAL);
        EXPECT_EQ(AmbientMusicSelector::select(zone, indio), MusicTrack::GENERAL_INDIO);
    }
    EXPECT_EQ(AmbientMusicSelector::select(MapZone::DUNGEON, regular), MusicTrack::DUNGEON);
    EXPECT_EQ(AmbientMusicSelector::select(MapZone::DUNGEON, indio), MusicTrack::DUNGEON_INDIO);
}

TEST(AmbientMusicSelectorTest, SelectsTownTracksForEveryTownZone) {
    const std::array zones{MapZone::TOWN_MARKET,           MapZone::COMMUNITY_CENTER,
                           MapZone::PIERRE_LAND,           MapZone::CLINT_LAND,
                           MapZone::MARNIE_LAND,           MapZone::ROBIN_LAND,
                           MapZone::COMMUNITY_CENTER_LAND, MapZone::DUNGEON_LAND,
                           MapZone::PIERRE_SHOP,           MapZone::CLINT_SHOP,
                           MapZone::MARNIE_SHOP,           MapZone::ROBIN_SHOP};
    const CharacterAppearance regular;
    for (const auto zone: zones) {
        EXPECT_EQ(AmbientMusicSelector::select(zone, regular), MusicTrack::TOWN);
        EXPECT_EQ(AmbientMusicSelector::select(zone, CharacterPresets::INDIO_SOLARI),
                  MusicTrack::TOWN_INDIO);
    }
}

TEST(AudioCatalogTest, ResolvesSoundEffectsWithoutInitializingAudio) {
    EXPECT_STREQ(AudioCatalog::soundEffectPath(SoundEffect::UI_CLICK),
                 "assets/Audio/SFX/selector_click.wav");
    EXPECT_STREQ(AudioCatalog::soundEffectPath(SoundEffect::ATTACK), "assets/Audio/SFX/attack.wav");
    EXPECT_STREQ(AudioCatalog::soundEffectPath(SoundEffect::DONATE), "assets/Audio/SFX/donate.wav");
    EXPECT_STREQ(AudioCatalog::soundEffectPath(SoundEffect::END_DAY),
                 "assets/Audio/SFX/end_day.wav");
}

}  // namespace
