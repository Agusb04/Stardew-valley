#ifndef LOBBY_H
#define LOBBY_H

#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/config/game_config.h"
#include "common/constants/lobby/CreateGameResult.h"
#include "common/constants/lobby/GameInfo.h"
#include "common/constants/lobby/GameResultCode.h"
#include "server/gameLoop.h"

class Lobby {
private:
    mutable std::mutex lobbyMtx;
    std::unordered_map<uint16_t, std::unique_ptr<GameLoop>> games;
    std::unordered_map<uint16_t, uint16_t> playerGames;
    uint16_t nextId{1};
    const GameConfig& config;
    bool autoStartGameLoops;

public:
    explicit Lobby(const GameConfig& config, bool autoStartGameLoops = false);
    ~Lobby();

    Lobby(const Lobby&) = delete;
    Lobby& operator=(const Lobby&) = delete;

    void removePlayer(uint16_t clientId);

    CreateGameResult createGame(uint16_t playerId, const std::string& playerName,
                                const std::string& gameName, uint8_t maxPlayers);

    GameResultCode joinGame(uint16_t gameId, uint16_t playerId, const std::string& playerName);

    std::vector<GameInfo> getListGames() const;

    GameLoop* getGameLoop(uint16_t gameId);
    GameLoop* getGameForPlayer(uint16_t clientId);

    void stopAll();
};

#endif
