#include "client/audio/AudioCatalog.h"

#include <algorithm>
#include <array>
#include <filesystem>
#include <string>

namespace AudioCatalog {

std::string musicPath(MusicTrack track) {
    std::array<const char*, 4> candidates{};

    switch (track) {
        case MusicTrack::STARTUP:
            candidates = {"assets/Audio/Music/startup_new.mp3", "assets/Audio/Music/startup.ogg",
                          "assets/Audio/Music/startup.mp3", "assets/Audio/Music/startup.wav"};
            break;
        case MusicTrack::STARTUP_INDIO:
            candidates = {"assets/Audio/Music/startup_indio.mp3",
                          "assets/Audio/Music/startup_new.mp3", "assets/Audio/Music/startup.ogg"};
            break;
        case MusicTrack::TOWN:
            candidates = {"assets/Audio/Music/town.ogg", "assets/Audio/Music/town.mp3",
                          "assets/Audio/Music/town.wav"};
            break;
        case MusicTrack::DUNGEON:
            candidates = {"assets/Audio/Music/dungeon_general.mp3",
                          "assets/Audio/Music/dungeon_general.ogg",
                          "assets/Audio/Music/dungeon_general.wav"};
            break;
        case MusicTrack::DUNGEON_INDIO:
            candidates = {"assets/Audio/Music/dungeon.ogg", "assets/Audio/Music/dungeon.mp3",
                          "assets/Audio/Music/dungeon.wav"};
            break;
        case MusicTrack::GENERAL:
            candidates = {"assets/Audio/Music/general.ogg", "assets/Audio/Music/general.mp3",
                          "assets/Audio/Music/general.wav"};
            break;
        case MusicTrack::TOWN_INDIO:
            candidates = {"assets/Audio/Music/town_indio.mp3", "assets/Audio/Music/town.mp3",
                          "assets/Audio/Music/town.ogg"};
            break;
        case MusicTrack::GENERAL_INDIO:
            candidates = {"assets/Audio/Music/general_indio.mp3", "assets/Audio/Music/general.mp3",
                          "assets/Audio/Music/general.ogg"};
            break;
    }

    const auto found = std::find_if(candidates.begin(), candidates.end(), [](const char* path) {
        return path != nullptr && std::filesystem::exists(path);
    });
    if (found != candidates.end()) {
        return *found;
    }
    return {};
}

const char* soundEffectPath(SoundEffect effect) {
    switch (effect) {
        case SoundEffect::UI_CLICK:
            return "assets/Audio/SFX/selector_click.wav";
        case SoundEffect::SELECT_SLOT:
            return "assets/Audio/SFX/select_slot.wav";
        case SoundEffect::TOOL_USE:
            return "assets/Audio/SFX/tool_use.wav";
        case SoundEffect::WATERING_CAN:
            return "assets/Audio/SFX/watering_can.wav";
        case SoundEffect::PLANT_CROP:
            return "assets/Audio/SFX/plant_crop.wav";
        case SoundEffect::HARVEST_CROP:
            return "assets/Audio/SFX/harvest_crop.wav";
        case SoundEffect::ATTACK:
            return "assets/Audio/SFX/attack.wav";
        case SoundEffect::COLLECT_ANIMAL_PRODUCT:
            return "assets/Audio/SFX/collect_animal_product.wav";
        case SoundEffect::NPC_INTERACT:
            return "assets/Audio/SFX/npc_interact.wav";
        case SoundEffect::CHEST_OPEN:
            return "assets/Audio/SFX/chest_open.wav";
        case SoundEffect::PLACE_DECORATION:
            return "assets/Audio/SFX/place_decoration.wav";
        case SoundEffect::GIFT:
            return "assets/Audio/SFX/gift.wav";
        case SoundEffect::DONATE:
            return "assets/Audio/SFX/donate.wav";
        case SoundEffect::END_DAY:
            return "assets/Audio/SFX/end_day.wav";
    }

    return "";
}

}  // namespace AudioCatalog
