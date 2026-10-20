#ifndef LOBBY_H
#define LOBBY_H
#include <mutex>
#include <unordered_map>
#include <vector>

#include "../../common/constants/ErrorCode.h"
#include "../../common/lobby/GameInfo.h"
#include "../model/gameWorld.h"
struct CreateGameResult {
    ErrorCode code;
    uint16_t gameId{0};
};
class Lobby {
private:
    mutable std::mutex lobbyMtx;
    std::unordered_map<uint16_t, GameWorld> games;
    std::unordered_map<uint16_t, GameInfo> gamesInfo;
    uint16_t nextId{1};

public:
    Lobby() = default;
    Lobby(const Lobby&) = delete;
    Lobby& operator=(const Lobby&) = delete;

    CreateGameResult createGame(uint16_t playerId, const std::string& playerName,
                                const std::string& gameName, uint8_t maxPlayers);

    ErrorCode joinGame(uint16_t gameId, uint16_t playerId, const std::string& playerName);

    std::vector<GameInfo> getListGames() const;
    GameWorld* getGame(uint16_t gameId);
};
#endif
