#ifndef GAMEINFO_H
#define GAMEINFO_H
#include <cstdint>
#include <string>

#include "common/constants/model/CharacterAppearance.h"
struct GameInfo {
    uint16_t id{0};
    std::string gameName;
    std::string ownerName;
    bool isMultiplayer{false};
    uint8_t maxPlayers{0};
    uint8_t currentPlayers{0};
    std::string mapId{"default"};
    bool cheatsEnabled{true};
};

// Partida guardada en disco, con los datos que pide el enunciado para "Retomar partida".
struct SavedGameInfo {
    std::string inviteCode;
    std::string gameName;
    std::string playerName;
    CharacterAppearance appearance;
    bool isMultiplayer{false};
    uint8_t maxPlayers{0};
    uint16_t day{1};
    bool completed{false};
    uint32_t elapsedSeconds{0};
    bool cheatsEnabled{true};
};
#endif
