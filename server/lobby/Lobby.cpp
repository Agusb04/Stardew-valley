#include "Lobby.h"

#include <algorithm>
#include <iterator>
#include <memory>
#include <string>
#include <utility>
#include <vector>

Lobby::Lobby(const GameConfig& config, bool autoStartGameLoops):
        config(config), autoStartGameLoops(autoStartGameLoops) {}

Lobby::~Lobby() { stopAll(); }

void Lobby::stopAll() {
    std::lock_guard<std::mutex> lock(lobbyMtx);
    for (auto& [id, loop]: games) {
        if (loop) {
            loop->stop();
        }
    }
    for (auto& [id, loop]: games) {
        if (loop) {
            loop->join();
        }
    }
}

void Lobby::removePlayer(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);
    playerGames.erase(clientId);
}

CreateGameResult Lobby::createGame(uint16_t playerId, const std::string& playerName,
                                   const std::string& gameName, uint8_t maxPlayers) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    if (playerGames.find(playerId) != playerGames.end()) {
        return CreateGameResult{GameResultCode::GAME_CREATION_FAILED, 0};
    }

    const uint16_t id = nextId++;

    GameInfo info;
    info.id = id;
    info.gameName = gameName;
    info.ownerName = playerName;
    info.maxPlayers = maxPlayers;

    auto newGameLoop = std::make_unique<GameLoop>(config, info);
    if (!newGameLoop->addPlayer(playerId, playerName)) {
        return CreateGameResult{GameResultCode::GAME_CREATION_FAILED, id};
    }

    if (autoStartGameLoops) {
        newGameLoop->start();
    }

    games.emplace(id, std::move(newGameLoop));
    playerGames[playerId] = id;

    return CreateGameResult{GameResultCode::OK, id};
}

GameResultCode Lobby::joinGame(uint16_t gameId, uint16_t playerId, const std::string& playerName) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    if (playerGames.find(playerId) != playerGames.end()) {
        return GameResultCode::INVALID_OPERATION;
    }

    auto it = games.find(gameId);
    if (it == games.end()) {
        return GameResultCode::GAME_NOT_FOUND;
    }

    GameLoop& gameLoop = *it->second;
    const GameResultCode result = gameLoop.joinPlayer(playerId, playerName);
    if (result != GameResultCode::OK) {
        return result;
    }

    playerGames[playerId] = gameId;
    return GameResultCode::OK;
}

std::vector<GameInfo> Lobby::getListGames() const {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    std::vector<GameInfo> list;
    list.reserve(games.size());

    for (const auto& [id, gameLoop]: games) {
        list.push_back(gameLoop->toGameInfo());
    }

    return list;
}

GameLoop* Lobby::getGameLoop(uint16_t gameId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    auto it = games.find(gameId);
    if (it == games.end()) {
        return nullptr;
    }
    return it->second.get();
}

GameLoop* Lobby::getGameForPlayer(uint16_t clientId) {
    std::lock_guard<std::mutex> lock(lobbyMtx);

    auto it = playerGames.find(clientId);
    if (it == playerGames.end()) {
        return nullptr;
    }

    auto gameIt = games.find(it->second);
    if (gameIt == games.end()) {
        return nullptr;
    }

    return gameIt->second.get();
}
