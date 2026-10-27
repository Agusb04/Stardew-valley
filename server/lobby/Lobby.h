#ifndef LOBBY_H
#define LOBBY_H
#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/commands/GameCommand.h"
#include "common/config/game_config.h"
#include "common/constants/lobby/CreateGameResult.h"
#include "common/constants/lobby/GameInfo.h"
#include "common/constants/lobby/GameResultCode.h"
#include "server/model/gameWorld.h"


class Lobby {
private:
    mutable std::mutex lobbyMtx;
    std::unordered_map<uint16_t, GameWorld> games;
    std::unordered_map<uint16_t, GameInfo> gamesInfo;
    std::unordered_map<uint16_t, uint16_t> playerGames;
    uint16_t nextId{1};
    const GameConfig& config;

public:
    explicit Lobby(const GameConfig& config);
    Lobby(const Lobby&) = delete;
    Lobby& operator=(const Lobby&) = delete;

    CreateGameResult createGame(uint16_t playerId, const std::string& playerName,
                                const std::string& gameName, uint8_t maxPlayers);

    GameResultCode joinGame(uint16_t gameId, uint16_t playerId, const std::string& playerName);

    std::vector<GameInfo> getListGames() const;

    bool executeGameCommand(uint16_t playerId, GameCommand& command);
    void updateTick(float deltaTime);
};
#endif
