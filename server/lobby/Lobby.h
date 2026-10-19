#ifndef LOBBY_H
#define LOBBY_H
#include <mutex>
#include <unordered_map>
#include <vector>

#include "../model/game_world.h"
class Lobby {
private:
    std::mutex lobbyMtx;
    std::unordered_map<uint16_t, GameWorld> games;

public:
    Lobby() = default;
    Lobby(const Lobby&) = delete;
    Lobby& operator=(const Lobby&) = delete;

    uint16_t createGame(const std::string& gameName, uint8_t maxPlayers);
    bool joinGame(const std::string& gameName, const uint16_t& playerId);
    std::vector<std::string> getListGames() const;
};

#endif
