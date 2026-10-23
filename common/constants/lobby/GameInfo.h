#ifndef GAMEINFO_H
#define GAMEINFO_H
#include <cstdint>
#include <string>
struct GameInfo {
    uint16_t id;
    std::string gameName;
    std::string ownerName;
    bool isMultiplayer;
    uint8_t maxPlayers;
    uint8_t currentPlayers;
};
#endif
