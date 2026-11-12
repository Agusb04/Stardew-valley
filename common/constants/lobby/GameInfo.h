#ifndef GAMEINFO_H
#define GAMEINFO_H
#include <cstdint>
#include <string>
struct GameInfo {
    uint16_t id{0};
    std::string gameName;
    std::string ownerName;
    bool isMultiplayer{false};
    uint8_t maxPlayers{0};
    uint8_t currentPlayers{0};
    std::string mapId{"default"};
};
#endif
